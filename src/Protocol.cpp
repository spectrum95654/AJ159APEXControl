#include "Protocol.h"
#include "Macro.h"
#include <algorithm>
#include <string>
namespace aj159apexcontrol {
namespace {
void checksum(Block& b) { unsigned s=0;for(unsigned i=0;i<7;++i)s+=b[i];b[7]=static_cast<std::uint8_t>(255-(s&255)); }
}

static std::uint8_t encode(int hz) {
    for (std::size_t i=0;i<Rates.size();++i) if(Rates[i]==hz) return Codes[i];
    throw std::runtime_error("Frecuencia no admitida.");
}
Report pack(const Block& b) { Report p{}; std::copy(b.begin(),b.end(),p.begin()+1); return p; }
BtReport packBluetooth(const Report& p) {
    BtReport b{}; b[0]=6;
    if(p[1]==0x77) b[1]=0x77;
    else { b[1]=0x55; std::copy(p.begin()+1,p.end(),b.begin()+2); }
    return b;
}
std::optional<Report> unpackBluetoothReply(const BtReport& b,std::uint8_t expected){
    if(b[0]!=6)return std::nullopt;
    Report p{};
    if(expected==0x77){
        if(b[1]==0x88)throw std::runtime_error("Mouse Bluetooth suspendido.");
        if(b[1]!=0x77||std::all_of(b.begin()+2,b.end(),[](auto v){return v==0;}))return std::nullopt;
        std::copy_n(b.begin()+1,64,p.begin()+1);return p;
    }
    // D0 and 96 return raw 64-byte bodies, not an echoed command byte.
    // 96 has no slot/page discriminator; verified twice and decoded before any write.
    if(b[1]!=0x55||(expected!=0xD0&&expected!=0x96&&b[2]!=expected))return std::nullopt;
    std::copy_n(b.begin()+2,64,p.begin()+1);return p;
}
Block probeRequest(Probe probe,unsigned profile) {
    if(probe!=Probe::Dpi && probe!=Probe::Buttons && probe!=Probe::Profile)
        throw std::runtime_error("Consulta no autorizada.");
    if(profile>7 || (probe==Probe::Profile && profile!=0)) throw std::runtime_error("Perfil no admitido.");
    Block b{}; b[0]=static_cast<std::uint8_t>(probe); b[1]=static_cast<std::uint8_t>(profile);
    checksum(b); return b;
}
bool looksLikeStatus(const Block& b) noexcept {
    return (b[0]==0||b[0]==1)&&b[1]==0&&b[2]<=100&&b[4]==0&&b[5]==1&&(b[6]==2||b[6]==3);
}
bool batteryAvailable(const Block& b) noexcept {
    return b[0]==0 && looksLikeStatus(b);
}
std::optional<unsigned> batteryPercent(Mode mode,const Block& b) noexcept {
    if(mode==Mode::Receiver&&batteryAvailable(b))return b[2];
    if(mode==Mode::Bluetooth&&b[0]==0x77&&b[1]<=100)return b[1];
    return std::nullopt;
}
unsigned readLe16(const Block& b,std::size_t offset) {
    if(offset>=b.size()-1) throw std::runtime_error("Offset fuera del bloque.");
    return static_cast<unsigned>(b[offset]) | (static_cast<unsigned>(b[offset+1])<<8);
}
Report clockPacket(unsigned y,unsigned m,unsigned d,unsigned h,unsigned min,unsigned s) {
    if(y>65535 || m<1 || m>12 || d<1 || d>31 || h>23 || min>59 || s>59) throw std::runtime_error("Fecha u hora inválida.");
    Report p{}; p[1]=0x28; p[8]=0xD7; p[9]=static_cast<std::uint8_t>(y>>8); p[10]=static_cast<std::uint8_t>(y);
    p[11]=static_cast<std::uint8_t>(m); p[12]=static_cast<std::uint8_t>(d); p[13]=static_cast<std::uint8_t>(h); p[14]=static_cast<std::uint8_t>(min); p[15]=static_cast<std::uint8_t>(s); return p;
}
int decode(const Block& b) {
    if(b[0]!=0xD3) throw std::runtime_error("Respuesta inesperada: no es D3.");
    for(std::size_t i=0;i<Codes.size();++i) if(b[9]==Codes[i]) return Rates[i];
    throw std::runtime_error("Código de frecuencia desconocido: "+std::to_string(b[9]));
}
Block buildWrite(const Block& current,int hz) {
    decode(current); Block b=current; b[0]=0x53; b[9]=encode(hz);
    checksum(b); return b;
}
Block buildD3Write(const Block& current,unsigned offset,unsigned value){
    if(current[0]!=0xD3||current[8]>7)throw std::runtime_error("D3 inválido.");
    if(!((offset==8&&value<=7)||(offset==10&&value>=1&&value<=10)))throw std::runtime_error("Parámetro D3 no autorizado.");
    Block b=current;b[0]=0x53;b[offset]=static_cast<std::uint8_t>(value);
    checksum(b);
    return b;
}
Block buildDpiWrite(const Block& current,unsigned profile,unsigned level,unsigned dpi){
    // Legacy CLI only edits an already enabled, symmetric level. Use the same
    // builder as the GUI to preserve RGB, validate the range and protect D4.
    if(level>=8||dpi==0)throw std::runtime_error("D4 o DPI inválido.");
    const auto x=readLe16(current,8+2*level);
    if(!x||x!=readLe16(current,24+2*level))
        throw std::runtime_error("Nivel deshabilitado o tablas DPI distintas; usa el editor X/Y.");
    const unsigned rgb=(unsigned(current[40+3*level])<<16)|
                       (unsigned(current[41+3*level])<<8)|current[42+3*level];
    return buildLevelWriteXY(current,profile,level,dpi,dpi,rgb,false);
}
Block buildButtonWrite(unsigned profile,unsigned slot,const std::array<std::uint8_t,4>& action){
    if(profile>7||!writableButtonSlot(slot)||!validButtonAction(action))throw std::runtime_error("Botón o asignación no autorizados.");
    if((slot==14||slot==15)&&action[0]==9&&action[1]==2)throw std::runtime_error("La rueda no admite macros mientras se pulsa.");
    Block b{};b[0]=0x50;b[1]=static_cast<std::uint8_t>(profile);b[2]=static_cast<std::uint8_t>(slot);std::copy(action.begin(),action.end(),b.begin()+8);
    checksum(b);
    return b;
}
unsigned settingValue(const Block& b,Setting setting){
    if(b[0]!=0xD3||b[8]>7)throw std::runtime_error("D3 inválido.");
    switch(setting){
    case Setting::Debounce:return b[10];case Setting::Profile:return b[8];
    case Setting::DoubleClick:return b[14];case Setting::ButtonToWheel:return b[16];
    case Setting::PowerSave:return (b[12]&16)!=0;
    case Setting::Scroll:return b[15];case Setting::Ripple:return (b[12]&4)!=0;
    case Setting::Lod:return b[0x34];case Setting::Straight:return b[0x35];
    case Setting::SleepBluetooth:return readLe16(b,0x28);case Setting::SleepReceiver:return readLe16(b,0x2C);
    }throw std::runtime_error("Parámetro desconocido.");
}
Block buildSettingWrite(const Block& current,Setting setting,unsigned value){
    settingValue(current,setting);Block b=current;b[0]=0x53;
    switch(setting){
    case Setting::Debounce:return buildD3Write(current,10,value);
    case Setting::Profile:return buildD3Write(current,8,value);
    case Setting::DoubleClick:case Setting::ButtonToWheel:
        if(value<1||value>255)throw std::runtime_error("Parámetro: 1-255.");
        b[setting==Setting::DoubleClick?14:16]=static_cast<std::uint8_t>(value);break;
    case Setting::Scroll:if(value<1||value>255)throw std::runtime_error("Scroll: 1-255 ms.");b[15]=static_cast<std::uint8_t>(value);break;
    case Setting::PowerSave:if(value>1)throw std::runtime_error("Ahorro: 0 o 1.");b[12]=static_cast<std::uint8_t>((b[12]&~16u)|(value?16u:0u));break;
    case Setting::Ripple:if(value>1)throw std::runtime_error("Ripple: 0 o 1.");b[12]=static_cast<std::uint8_t>((b[12]&~4u)|(value?4u:0u));break;
    case Setting::Lod:if(value>2)throw std::runtime_error("LOD: 0, 1 o 2.");b[0x34]=static_cast<std::uint8_t>(value);break;
    case Setting::Straight:if(value>1)throw std::runtime_error("Straight: 0 o 1.");b[0x35]=static_cast<std::uint8_t>(value);break;
    case Setting::SleepBluetooth:case Setting::SleepReceiver:{
        // Official APEX descriptor: 0–60 minutes; retain the observed 20 s.
        if(!validSleep(value))throw std::runtime_error("Suspensión: desactivada, 20 s o 1–60 minutos.");
        unsigned o=setting==Setting::SleepBluetooth?0x28:0x2C;b[o]=static_cast<std::uint8_t>(value);b[o+1]=static_cast<std::uint8_t>(value>>8);break;}
    default:throw std::runtime_error("Parámetro desconocido.");
    }checksum(b);return b;
}
Block buildGeneralWrite(const Block& current,const GeneralValues& values){
    Block b=current;
    for(std::size_t i=0;i<GeneralFields.size();++i){
        if(settingValue(current,GeneralFields[i])==values[i])continue;
        b[0]=0xD3;
        b=buildSettingWrite(b,GeneralFields[i],values[i]);
    }
    b[0]=0x53;checksum(b);return b;
}
Block buildLevelWrite(const Block& current,unsigned profile,unsigned level,unsigned dpi,unsigned rgb,bool select){
    if(level<8&&readLe16(current,8+2*level)!=readLe16(current,24+2*level))throw std::runtime_error("Usa el editor X/Y para tablas distintas.");
    return buildLevelWriteXY(current,profile,level,dpi,dpi,rgb,select);
}
DpiTable readDpiTable(const Block& current){
    if(current[0]!=0xD4||current[1]>7||current[2]>7)throw std::runtime_error("D4 inválido.");
    DpiTable levels{};
    for(unsigned i=0;i<levels.size();++i){
        levels[i]={readLe16(current,8+2*i),readLe16(current,24+2*i),
            (unsigned(current[40+3*i])<<16)|(unsigned(current[41+3*i])<<8)|current[42+3*i]};
    }
    return levels;
}
Block buildDpiTableWrite(const Block& current,unsigned profile,const DpiTable& levels,unsigned active){
    const auto old=readDpiTable(current);
    if(profile>7||current[1]!=profile||active>=levels.size())throw std::runtime_error("D4 o perfil inválido.");
    Block b=current;b[0]=0x54;
    for(unsigned i=0;i<levels.size();++i){
        const auto& v=levels[i];
        const auto valid=[](unsigned value,unsigned previous){return value<=65535&&(value==previous||value==0||validDpi(value));};
        if((v.x==0)!=(v.y==0)||!valid(v.x,old[i].x)||!valid(v.y,old[i].y)||v.rgb>0xFFFFFF)
            throw std::runtime_error("Nivel "+std::to_string(i+1)+": ambos ejes en cero o DPI válidos (50–42000, paso 50).");
        // Only expand the previously identified 06 layout. Never shrink.
        if(v.x&&i>=b[3]){
            if(b[3]!=6)throw std::runtime_error("Campo 03 de D4 desconocido; ampliación cancelada.");
            b[3]=8;
        }
        if(v.x&&b[3]>8)throw std::runtime_error("Campo 03 de D4 desconocido; escritura cancelada.");
        for(unsigned o:{8u+2*i,24u+2*i}){
            const auto value=o<24?v.x:v.y;
            b[o]=static_cast<std::uint8_t>(value);b[o+1]=static_cast<std::uint8_t>(value>>8);
        }
        for(unsigned j=0;j<3;++j)b[40+3*i+j]=static_cast<std::uint8_t>(v.rgb>>(16-8*j));
    }
    if(!levels[active].x||!levels[active].y)throw std::runtime_error("Elige un nivel activo habilitado.");
    b[2]=static_cast<std::uint8_t>(active);checksum(b);return b;
}
Block buildLevelWriteXY(const Block& current,unsigned profile,unsigned level,unsigned dpi,unsigned y,unsigned rgb,bool select){
    if(level>=8)throw std::runtime_error("Nivel DPI inválido.");
    auto levels=readDpiTable(current);
    levels[level]={dpi,y,rgb};
    return buildDpiTableWrite(current,profile,levels,select?level:current[2]);
}
namespace {
bool supportedKey(unsigned k){return (k>=4&&k<=0x73)||(k>=0xE0&&k<=0xE7);}
bool dataEqual(const Block& a,const Block& b){return std::equal(a.begin()+8,a.end(),b.begin()+8);}
bool dpiEqual(const Block& a,const Block& b){return std::equal(a.begin()+1,a.begin()+7,b.begin()+1)&&dataEqual(a,b);}
}
bool validButtonAction(const ButtonAction& a) noexcept {
    if(a==ButtonAction{0,0,0xE3,0x2D}||a==ButtonAction{0,0,0xE3,0x2E})return true;
    if(a[0]==0){bool ended=false;for(unsigned i=1;i<4;++i){if(!a[i]){ended=true;continue;}if(ended||!supportedKey(a[i]))return false;for(unsigned j=1;j<i;++j)if(a[j]==a[i])return false;}return true;}
    if(a[0]==1)return a[1]==0&&((a[3]==0&&a[2]>=0xF0&&a[2]<=0xF4)||(a[2]==0xF5&&(a[3]==1||a[3]==255)));
    if(a[0]==3&&a[1]==0){
        const auto usage=unsigned(a[2])|(unsigned(a[3])<<8);
        for(unsigned v:{0xB5u,0xB6u,0xB7u,0xCDu,0xE2u,0xE9u,0xEAu,0x6Fu,0x70u,0x183u,0x18Au,0x192u,0x194u,0x221u,0x223u,0x224u,0x227u})if(usage==v)return true;
        return false;
    }
    if(a[0]==6)return a==ButtonAction{6,0x80,0,0};
    if(a[0]==8)return a[1]==0&&a[2]>=1&&a[2]<=3&&a[3]==0;
    if(a[0]==0x0A)return a[1]==24&&a[2]==0&&a[3]==0;
    if(a[0]==9)return a[1]<=2&&a[2]<20&&a[3]==0;
    if(a[0]==0x14)return a[1]==0&&a[3]==0&&a[2]<=2;
    if(a[0]==0x0B)return supportedKey(a[1])&&a[1]<0xE0&&a[2]>0&&a[3]>0;
    return false;
}
void Protocol::send(std::initializer_list<std::uint8_t> bytes) { Block b{}; if(bytes.size()>b.size()) throw std::runtime_error("Paquete demasiado largo."); std::copy(bytes.begin(),bytes.end(),b.begin()); io.send(pack(b)); }
Block Protocol::receive() { const auto p=io.receive(); if(p[0]!=0) throw std::runtime_error("Report ID inesperado."); Block b{}; std::copy(p.begin()+1,p.end(),b.begin()); return b; }
Block Protocol::status() { if(io.mode()==Mode::Bluetooth){send({0x77});return receive();} if(!supportsBattery(io.mode()))throw std::runtime_error("Batería no disponible por USB cableado.");io.delay(10); send({0xF7}); io.delay(10); return receive(); }
void Protocol::waitReady(bool reading) {
    for(int n=0;n<5;++n) { io.delay(100); const auto b=status(); if((b[6]==2||b[6]==3)&&b[4]==0&&(reading?b[0]==1:b[5]==1)) return; }
    throw std::runtime_error(reading?"No se recibió confirmación de lectura. Mueve el mouse e intenta de nuevo.":"Mouse no disponible. Enciéndelo en modo 2.4G y muévelo.");
}
void Protocol::route() { waitReady(false); io.delay(10); send({0xF6,0x05}); io.delay(10); send({0xFE,0x40}); io.delay(10); }
Block Protocol::query(const Block& request,bool legacyRoute){
    if(io.mode()==Mode::Receiver){if(legacyRoute)route();else waitReady(false);io.send(pack(request));io.delay(10);waitReady(true);io.delay(10);send({0xFC});io.delay(10);}
    else {io.send(pack(request));if(io.mode()==Mode::Cable)io.delay(30);}
    return receive();
}
Block Protocol::readBlock() { return readConfig(true); }
Block Protocol::readConfig(bool legacyRoute) { Block request{0xD3,0,0,0,0,0,0,0x2C};auto b=query(request,legacyRoute); if(b[0]!=0xD3||b[8]>7||b==request) throw std::runtime_error("Respuesta D3 inválida, eco o perfil fuera de rango."); return b; }
Block Protocol::readProbe(Probe probe,unsigned profile) {
    const auto request=probeRequest(probe,profile); // validate before I/O
    if(probe==Probe::Profile&&io.mode()!=Mode::Receiver)throw std::runtime_error("85 no validado en este transporte; usa D3.");
    return query(request);
}
StableButtons Protocol::readStableButtons(unsigned profile){return stableButtons(profile,true);}
StableButtons Protocol::stableButtons(unsigned profile,bool legacyRoute){
    const auto request=probeRequest(Probe::Buttons,profile);
    StableButtons result{};Block previous{};bool have=false;
    for(unsigned i=0;i<4;++i){
        result.block=query(request,legacyRoute);++result.attempts;
        if(result.block==request||looksLikeStatus(result.block)||std::all_of(result.block.begin(),result.block.end(),[](auto v){return v==0;})){have=false;continue;}
        if(have&&previous==result.block){result.consistent=true;return result;}
        previous=result.block;have=true;
    }return result;
}
int Protocol::readRate() { if(!supportsRate(io.mode()))throw std::runtime_error("Frecuencia no disponible por Bluetooth.");return decode(readBlock()); }
bool Protocol::setRate(int hz) {
    if(!supportsRate(io.mode(),hz))throw std::runtime_error("Frecuencia no habilitada en este transporte.");
    const auto before=readBlock(); if(decode(before)==hz) return false;
    const auto command=buildWrite(before,hz); if(io.mode()==Mode::Receiver)route();
    try {
        io.send(pack(command)); io.delay(150);
        Block after{}; bool confirmed=false;
        for(int attempt=0;attempt<3;++attempt) {
            after=readBlock(); if(decode(after)==hz) { confirmed=true; break; } if(attempt<2) io.delay(150);
        }
        if(!confirmed) throw std::runtime_error("Frecuencia solicitada no confirmada.");
        for(std::size_t i=8;i<64;++i) if(i!=9&&before[i]!=after[i]) throw std::runtime_error("Otro byte D3 cambio: posición "+std::to_string(i)+". Revisa los ajustes.");
    } catch(const std::exception& e) { throw std::runtime_error(std::string("Escritura intentada; no se revierte automáticamente. ")+e.what()); }
    return true;
}
void Protocol::writeBlock(const Block& command){if(io.mode()==Mode::Receiver)route();io.send(pack(command));io.delay(150);}
bool Protocol::commitSetting(const Block& before,Setting setting,unsigned value) {
    return commitConfig(before,buildSettingWrite(before,setting,value));
}
bool Protocol::commitConfig(const Block& before,const Block& command,Block* verified){
    if(dataEqual(command,before)){if(verified)*verified=before;return false;}
    // BLE has no configurable polling rate; preserve byte 09 even if unknown.
    if(io.mode()==Mode::Receiver)decode(before);
    if(io.mode()==Mode::Cable&&decode(before)>1000)
        throw std::runtime_error("D3 contiene una frecuencia superior al límite USB; ajústala primero.");
    writeBlock(command);
    const auto after=readBlock();
    if(!dataEqual(after,command))
        throw std::runtime_error("Escritura intentada; D3 no coincide. No se revierte automáticamente.");
    if(verified)*verified=after;
    return true;
}
bool Protocol::setDebounce(unsigned ms){return commitSetting(readBlock(),Setting::Debounce,ms);}
bool Protocol::setProfile(unsigned profile){return commitSetting(readBlock(),Setting::Profile,profile);}
bool Protocol::commitDpi(const Block& before,const Block& command,unsigned profile,Block* verified) {
    if(dpiEqual(before,command)){if(verified)*verified=before;return false;}
    if(readBlock()[8]!=profile)throw std::runtime_error("El perfil cambió antes de escribir.");
    writeBlock(command);
    const auto after=readProbe(Probe::Dpi,profile);
    if(after[0]!=0xD4||!dpiEqual(after,command)||readBlock()[8]!=profile)
        throw std::runtime_error("Escritura intentada; D4 no coincide. No se revierte automáticamente.");
    if(verified)*verified=after;
    return true;
}
bool Protocol::setDpi(unsigned level,unsigned dpi){
    const auto profile=readBlock()[8];
    const auto before=readProbe(Probe::Dpi,profile);
    return commitDpi(before,buildDpiWrite(before,profile,level,dpi),profile);
}
bool Protocol::setForward(bool mute){
    const auto profile=readBlock()[8];
    const auto before=readStableButtons(profile);
    if(!before.consistent)throw std::runtime_error("D0 inconsistente; escritura cancelada.");
    const ButtonAction action=mute?ButtonAction{3,0,0xE2,0}:ButtonAction{1,0,0xF4,0};
    return commitButton(before.block,buildButtonWrite(profile,3,action),profile,3,action);
}
bool Protocol::applySetting(const Block& snapshot,Setting setting,unsigned value){
    const auto before=readBlock();
    if(!dataEqual(before,snapshot)||snapshot[0]!=0xD3)
        throw std::runtime_error("D3 cambió desde la lectura; vuelve a leer.");
    return commitSetting(before,setting,value);
}
bool Protocol::applyGeneral(const Block& snapshot,const GeneralValues& values,Block* verified){
    const auto before=readBlock();
    if(snapshot[0]!=0xD3||!dataEqual(before,snapshot))
        throw std::runtime_error("D3 cambió desde la lectura; vuelve a leer.");
    return commitConfig(before,buildGeneralWrite(before,values),verified);
}
bool Protocol::applyLevel(const Block& snapshot,unsigned level,unsigned dpi,unsigned rgb,bool select){
    return applyLevelXY(snapshot,level,dpi,dpi,rgb,select);
}
bool Protocol::applyDpiCommand(const Block& snapshot,const Block& command,Block* verified){
    const auto profile=readBlock()[8];const auto before=readProbe(Probe::Dpi,profile);
    if(snapshot[0]!=0xD4||before[0]!=0xD4||before[1]!=profile||!dpiEqual(before,snapshot))throw std::runtime_error("D4 o perfil cambió desde la lectura; vuelve a leer.");
    return commitDpi(before,command,profile,verified);
}
bool Protocol::applyDpiTable(const Block& snapshot,const DpiTable& levels,unsigned active,Block* verified){
    return applyDpiCommand(snapshot,buildDpiTableWrite(snapshot,snapshot[1],levels,active),verified);
}
bool Protocol::applyLevelXY(const Block& snapshot,unsigned level,unsigned dpi,unsigned y,unsigned rgb,bool select,Block* verified){
    return applyDpiCommand(snapshot,buildLevelWriteXY(snapshot,snapshot[1],level,dpi,y,rgb,select),verified);
}
bool hasUsableLeftClick(const Block& buttons) noexcept {
    // A wheel direction cannot hold a button for dragging; count only physical press buttons.
    constexpr ButtonAction left{1,0,0xF0,0};
    for(unsigned slot=0;slot<=4;++slot)
        if(std::equal(left.begin(),left.end(),buttons.begin()+4*slot))return true;
    return false;
}
bool Protocol::commitButton(const Block& before,const Block& command,unsigned profile,unsigned slot,const ButtonAction& action){
    auto expected=before;
    std::copy(action.begin(),action.end(),expected.begin()+4*slot);
    if(expected==before)return false;
    if(!hasUsableLeftClick(expected))throw std::runtime_error("Conserva al menos un botón físico pulsable con la función Clic izquierdo. Asígnala a otro botón primero.");
    if(readBlock()[8]!=profile)throw std::runtime_error("El perfil cambió antes de escribir.");
    writeBlock(command);
    const auto after=readStableButtons(profile);
    if(!after.consistent||after.block!=expected||readBlock()[8]!=profile)
        throw std::runtime_error("Escritura intentada; D0 no coincide. No se revierte automáticamente.");
    return true;
}
bool Protocol::applyButton(unsigned profile,const Block& snapshot,unsigned slot,const ButtonAction& action){
    // Validate the requested write before performing I/O.
    const auto command=buildButtonWrite(profile,slot,action);
    if(readBlock()[8]!=profile)throw std::runtime_error("El perfil cambió; vuelve a leer.");
    const auto before=readStableButtons(profile);
    if(!before.consistent||before.block!=snapshot)
        throw std::runtime_error("D0 cambió o es inconsistente; vuelve a leer.");
    return commitButton(before.block,command,profile,slot,action);
}
std::uint32_t decodeIdentity(const Block& b){
    const auto id=std::uint32_t(b[1])|(std::uint32_t(b[2])<<8)|(std::uint32_t(b[3])<<16)|(std::uint32_t(b[4])<<24);
    if(b[0]!=0x8F||id==0||id==0xFFFFFFFFu)throw std::runtime_error("Identidad no confirmada.");
    return id;
}
unsigned decodeFirmware(const Block& b,Mode mode){
    if(!supportsFirmwareRead(mode))throw std::runtime_error("Versión por receptor pendiente de validacion.");
    const unsigned offset=mode==Mode::Bluetooth?2:1;
    if(b[0]!=(mode==Mode::Bluetooth?0x77:0x80))throw std::runtime_error("Respuesta versión inválida.");
    const auto version=readLe16(b,offset);
    if(version==0||version==0xFFFF)throw std::runtime_error("Versión no confirmada.");
    return version;
}
Block Protocol::identity(){
    const Block request{0x8F,0,0,0,0,0,0,0x70};
    const auto b=query(request);decodeIdentity(b);return b;
}
Block Protocol::firmware(){
    if(!supportsFirmwareRead(io.mode()))throw std::runtime_error("Versión por receptor pendiente de validacion.");
    const auto b=io.mode()==Mode::Bluetooth?status():query(Block{0x80,0,0,0,0,0,0,0x7F});
    decodeFirmware(b,io.mode());return b;
}
void Protocol::setCountdown(unsigned seconds){
    if(io.mode()==Mode::Bluetooth)throw std::runtime_error("Cuenta regresiva aún no validada por BLE.");
    const auto cmd=countdownPacket(seconds);readBlock();writeBlock(cmd);
}
MacroBytes Protocol::readMacro(unsigned slot){
    MacroBytes raw{};
    for(unsigned page=0;page<4;++page){
        const auto req=macroReadPacket(slot,page);const auto reply=query(req);
        if(reply==req||looksLikeStatus(reply))throw std::runtime_error("Respuesta macro inesperada o eco.");
        std::copy(reply.begin(),reply.end(),raw.begin()+64*page);
    }
    return raw;
}
bool Protocol::applyMacro(unsigned slot,const MacroBytes& snapshot,const MacroBytes& draft,MacroBytes* verified,bool allowEmpty){
    const auto packets=macroWritePackets(slot,draft,allowEmpty);
    const auto expected=decodeMacro(draft);decodeMacro(snapshot);
    const auto before=readMacro(slot);if(before!=snapshot||readMacro(slot)!=before)throw std::runtime_error("Macro cambió o lectura inconsistente; vuelve a leer.");
    if(decodeMacro(before)==expected){if(verified)*verified=before;return false;}
    for(const auto& packet:packets)writeBlock(packet);
    io.delay(500);
    const auto after=readMacro(slot);if(decodeMacro(after)!=expected||readMacro(slot)!=after)throw std::runtime_error("Macro escrita pero no verificada; no se repite automáticamente.");
    if(verified)*verified=after;return true;
}
Block Protocol::readTftVersion(){
    if(io.mode()!=Mode::Receiver)throw std::runtime_error("Consulta TFT exclusiva de la base.");
    const Block request{0xAD,0,0,0,0,0,0,0x52};
    io.send(pack(request));io.delay(5);
    const auto b=receive();
    if(b[0]!=0xAD||b==request)throw std::runtime_error("Respuesta AD inválida o eco de consulta.");
    const auto oled=readLe16(b,1),flash=readLe16(b,3);
    if((oled==0||oled==0xFFFF)&&(flash==0||flash==0xFFFF))throw std::runtime_error("Versiones TFT/flash no confirmadas.");
    return b;
}
void Protocol::syncClock(unsigned y,unsigned m,unsigned d,unsigned h,unsigned min,unsigned s) { if(io.mode()!=Mode::Receiver)throw std::runtime_error("Reloj exclusivo de la base.");io.send(clockPacket(y,m,d,h,min,s)); }
}
