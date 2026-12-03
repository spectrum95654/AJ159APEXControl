#include "Protocol.h"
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
unsigned readLe16(const Block& b,std::size_t offset) {
    if(offset>=b.size()-1) throw std::runtime_error("Offset fuera del bloque.");
    return static_cast<unsigned>(b[offset]) | (static_cast<unsigned>(b[offset+1])<<8);
}
Report clockPacket(unsigned y,unsigned m,unsigned d,unsigned h,unsigned min,unsigned s) {
    if(y>65535 || m<1 || m>12 || d<1 || d>31 || h>23 || min>59 || s>59) throw std::runtime_error("Fecha u hora invalida.");
    Report p{}; p[1]=0x28; p[8]=0xD7; p[9]=static_cast<std::uint8_t>(y>>8); p[10]=static_cast<std::uint8_t>(y);
    p[11]=static_cast<std::uint8_t>(m); p[12]=static_cast<std::uint8_t>(d); p[13]=static_cast<std::uint8_t>(h); p[14]=static_cast<std::uint8_t>(min); p[15]=static_cast<std::uint8_t>(s); return p;
}
int decode(const Block& b) {
    if(b[0]!=0xD3) throw std::runtime_error("Respuesta inesperada: no es D3.");
    for(std::size_t i=0;i<Codes.size();++i) if(b[9]==Codes[i]) return Rates[i];
    throw std::runtime_error("Codigo de frecuencia desconocido: "+std::to_string(b[9]));
}
Block buildWrite(const Block& current,int hz) {
    decode(current); Block b=current; b[0]=0x53; b[9]=encode(hz);
    checksum(b); return b;
}
Block buildD3Write(const Block& current,unsigned offset,unsigned value){
    if(current[0]!=0xD3||current[8]>7)throw std::runtime_error("D3 invalido.");
    if(!((offset==8&&value<=7)||(offset==10&&value>=1&&value<=10)))throw std::runtime_error("Parametro D3 no autorizado.");
    Block b=current;b[0]=0x53;b[offset]=static_cast<std::uint8_t>(value);
    checksum(b);
    return b;
}
Block buildDpiWrite(const Block& current,unsigned profile,unsigned level,unsigned dpi){
    if(profile>7||current[0]!=0xD4||current[1]!=profile||current[2]>7||level>=8||dpi==0||dpi>65535)throw std::runtime_error("D4 o DPI invalido.");
    if(!readLe16(current,8+2*level)||readLe16(current,8+2*level)!=readLe16(current,24+2*level))throw std::runtime_error("Nivel deshabilitado o tablas DPI distintas.");
    Block b=current;b[0]=0x54;for(unsigned o:{8u+2*level,24u+2*level}){b[o]=static_cast<std::uint8_t>(dpi);b[o+1]=static_cast<std::uint8_t>(dpi>>8);}checksum(b);return b;
}
Block buildButtonWrite(unsigned profile,unsigned slot,const std::array<std::uint8_t,4>& action){
    if(profile>7||slot<1||slot>4||!validButtonAction(action))throw std::runtime_error("Boton o asignacion no autorizados.");
    Block b{};b[0]=0x50;b[1]=static_cast<std::uint8_t>(profile);b[2]=static_cast<std::uint8_t>(slot);std::copy(action.begin(),action.end(),b.begin()+8);
    checksum(b);
    return b;
}
unsigned settingValue(const Block& b,Setting setting){
    if(b[0]!=0xD3||b[8]>7)throw std::runtime_error("D3 invalido.");
    switch(setting){
    case Setting::Debounce:return b[10];case Setting::Profile:return b[8];
    case Setting::Scroll:return b[15];case Setting::Ripple:return (b[12]&4)!=0;
    case Setting::Lod:return b[0x34];case Setting::Straight:return b[0x35];
    case Setting::SleepBluetooth:return readLe16(b,0x28);case Setting::SleepReceiver:return readLe16(b,0x2C);
    }throw std::runtime_error("Parametro desconocido.");
}
Block buildSettingWrite(const Block& current,Setting setting,unsigned value){
    settingValue(current,setting);Block b=current;b[0]=0x53;
    switch(setting){
    case Setting::Debounce:return buildD3Write(current,10,value);
    case Setting::Profile:return buildD3Write(current,8,value);
    case Setting::Scroll:if(value<1||value>255)throw std::runtime_error("Scroll: 1-255 ms.");b[15]=static_cast<std::uint8_t>(value);break;
    case Setting::Ripple:if(value>1)throw std::runtime_error("Ripple: 0 o 1.");b[12]=static_cast<std::uint8_t>((b[12]&~4u)|(value?4u:0u));break;
    case Setting::Lod:if(value>2)throw std::runtime_error("LOD: 0, 1 o 2.");b[0x34]=static_cast<std::uint8_t>(value);break;
    case Setting::Straight:if(value>1)throw std::runtime_error("Straight: 0 o 1.");b[0x35]=static_cast<std::uint8_t>(value);break;
    case Setting::SleepBluetooth:case Setting::SleepReceiver:{
        // Restrict to observed settings until the full official range is confirmed.
        if(!(value==0||value==20||(setting==Setting::SleepBluetooth?value==120:value==60)))throw std::runtime_error("Suspension: usa solo valores observados.");
        unsigned o=setting==Setting::SleepBluetooth?0x28:0x2C;b[o]=static_cast<std::uint8_t>(value);b[o+1]=static_cast<std::uint8_t>(value>>8);break;}
    default:throw std::runtime_error("Parametro desconocido.");
    }checksum(b);return b;
}
Block buildLevelWrite(const Block& current,unsigned profile,unsigned level,unsigned dpi,unsigned rgb,bool select){
    if(level<8&&readLe16(current,8+2*level)!=readLe16(current,24+2*level))throw std::runtime_error("Usa el editor X/Y para tablas distintas.");
    return buildLevelWriteXY(current,profile,level,dpi,dpi,rgb,select);
}
Block buildLevelWriteXY(const Block& current,unsigned profile,unsigned level,unsigned dpi,unsigned y,unsigned rgb,bool select){
    if(profile>7||current[0]!=0xD4||current[1]!=profile||current[2]>7||level>=8||rgb>0xFFFFFF)throw std::runtime_error("D4 invalido.");
    const auto old=readLe16(current,8+2*level);
    const auto oldY=readLe16(current,24+2*level);
    if((dpi==0)!=(y==0))throw std::runtime_error("Ambos ejes deben estar activos o deshabilitados.");
    if(y>65535||(y!=oldY&&y!=0&&(y<400||y>12800||y%50)))throw std::runtime_error("DPI Y fuera del rango de prueba.");
    if(dpi!=old&&dpi!=0&&(dpi<400||dpi>12800||dpi%50))throw std::runtime_error("DPI de prueba: 400-12800, pasos de 50.");
    if(dpi>65535)throw std::runtime_error("DPI invalido.");
    if(!dpi&&(select||current[2]==level))throw std::runtime_error("Selecciona otro nivel antes de deshabilitar el activo.");
    // Field 03 is not the enabled count; never invent its update semantics.
    if((!old||!oldY)&&dpi&&(current[3]>8||level>=current[3]))throw std::runtime_error("Activar fuera del campo 03 no validado; usa configurador oficial.");
    Block b=current;b[0]=0x54;
    for(unsigned o:{8u+2*level,24u+2*level}){const auto v=o<24?dpi:y;b[o]=static_cast<std::uint8_t>(v);b[o+1]=static_cast<std::uint8_t>(v>>8);}
    for(unsigned j=0;j<3;++j)b[40+3*level+j]=static_cast<std::uint8_t>(rgb>>(16-8*j));
    if(select)b[2]=static_cast<std::uint8_t>(level);
    checksum(b);
    return b;
}
namespace {
bool supportedKey(unsigned k){return (k>=4&&k<=0x2C)||(k>=0x3A&&k<=0x45)||(k>=0xE0&&k<=0xE7);}
bool dataEqual(const Block& a,const Block& b){return std::equal(a.begin()+8,a.end(),b.begin()+8);}
bool dpiEqual(const Block& a,const Block& b){return std::equal(a.begin()+1,a.begin()+7,b.begin()+1)&&dataEqual(a,b);}
}
bool validButtonAction(const ButtonAction& a) noexcept {
    if(a[0]==0){bool ended=false;for(unsigned i=1;i<4;++i){if(!a[i]){ended=true;continue;}if(ended||!supportedKey(a[i]))return false;for(unsigned j=1;j<i;++j)if(a[j]==a[i])return false;}return true;}
    if(a[0]==1)return a[1]==0&&a[3]==0&&a[2]>=0xF0&&a[2]<=0xF4;
    if(a[0]==3)return a[1]==0&&a[3]==0&&(a[2]==0xE2||a[2]==0xE9||a[2]==0xEA);
    if(a[0]==0x14)return a[1]==0&&a[3]==0&&a[2]<=2;
    if(a[0]==0x0B)return supportedKey(a[1])&&a[1]<0xE0&&a[2]>0&&a[3]>0;
    return false;
}
void Protocol::send(std::initializer_list<std::uint8_t> bytes) { Block b{}; if(bytes.size()>b.size()) throw std::runtime_error("Paquete demasiado largo."); std::copy(bytes.begin(),bytes.end(),b.begin()); io.send(pack(b)); }
Block Protocol::receive() { const auto p=io.receive(); if(p[0]!=0) throw std::runtime_error("Report ID inesperado."); Block b{}; std::copy(p.begin()+1,p.end(),b.begin()); return b; }
Block Protocol::status() { if(io.mode()==Mode::Bluetooth){send({0x77});return receive();} if(!supportsBattery(io.mode()))throw std::runtime_error("Bateria no disponible por USB cableado.");io.delay(10); send({0xF7}); io.delay(10); return receive(); }
void Protocol::waitReady(bool reading) {
    for(int n=0;n<5;++n) { io.delay(100); const auto b=status(); if((b[6]==2||b[6]==3)&&b[4]==0&&(reading?b[0]==1:b[5]==1)) return; }
    throw std::runtime_error(reading?"No se recibio confirmacion de lectura. Mueve el mouse e intenta de nuevo.":"Mouse no disponible. Enciendelo en modo 2.4G y muevelo.");
}
void Protocol::route() { waitReady(false); io.delay(10); send({0xF6,0x05}); io.delay(10); send({0xFE,0x40}); io.delay(10); }
Block Protocol::query(const Block& request,bool legacyRoute){
    if(io.mode()==Mode::Receiver){if(legacyRoute)route();else waitReady(false);io.send(pack(request));io.delay(10);waitReady(true);io.delay(10);send({0xFC});io.delay(10);}
    else {io.send(pack(request));if(io.mode()==Mode::Cable)io.delay(30);}
    return receive();
}
Block Protocol::readBlock() { return readConfig(true); }
Block Protocol::readConfig(bool legacyRoute) { Block request{0xD3,0,0,0,0,0,0,0x2C};auto b=query(request,legacyRoute); if(b[0]!=0xD3||b[8]>7||b==request) throw std::runtime_error("Respuesta D3 invalida, eco o perfil fuera de rango."); return b; }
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
        if(looksLikeStatus(result.block)||std::all_of(result.block.begin(),result.block.end(),[](auto v){return v==0;})){have=false;continue;}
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
        for(std::size_t i=8;i<64;++i) if(i!=9&&before[i]!=after[i]) throw std::runtime_error("Otro byte D3 cambio: posicion "+std::to_string(i)+". Revisa los ajustes.");
    } catch(const std::exception& e) { throw std::runtime_error(std::string("Escritura intentada; no se revierte automaticamente. ")+e.what()); }
    return true;
}
void Protocol::writeBlock(const Block& command){if(io.mode()==Mode::Receiver)route();io.send(pack(command));io.delay(150);}
bool Protocol::setD3Field(unsigned offset,unsigned value){
    const auto before=readBlock();const auto command=buildD3Write(before,offset,value);if(before[offset]==value)return false;
    if(io.mode()==Mode::Cable&&decode(before)>1000)throw std::runtime_error("D3 contiene frecuencia superior a limite USB; ajustala explicitamente primero.");
    writeBlock(command);const auto after=readBlock();for(unsigned i=8;i<64;++i)if(after[i]!=(i==offset?value:before[i]))throw std::runtime_error("Escritura intentada; D3 no coincide. No se revierte automaticamente.");
    return true;
}
bool Protocol::setDebounce(unsigned ms){return setD3Field(10,ms);}
bool Protocol::setProfile(unsigned profile){return setD3Field(8,profile);}
bool Protocol::setDpi(unsigned level,unsigned dpi){
    const auto profile=readBlock()[8];const auto before=readProbe(Probe::Dpi,profile);const auto command=buildDpiWrite(before,profile,level,dpi);if(readLe16(before,8+2*level)==dpi)return false;
    if(readBlock()[8]!=profile)throw std::runtime_error("Perfil cambio antes de escribir.");
    writeBlock(command);const auto after=readProbe(Probe::Dpi,profile);
    if(after[0]!=0xD4||after[1]!=profile||!std::equal(after.begin()+2,after.begin()+7,command.begin()+2)||!std::equal(after.begin()+8,after.end(),command.begin()+8))throw std::runtime_error("Escritura intentada; D4 no coincide. No se revierte automaticamente.");
    return true;
}
bool Protocol::setForward(bool mute){
    const auto profile=readBlock()[8];const auto before=readStableButtons(profile);if(!before.consistent)throw std::runtime_error("D0 inconsistente; escritura cancelada.");
    const std::array<std::uint8_t,4> action=mute?std::array<std::uint8_t,4>{3,0,0xE2,0}:std::array<std::uint8_t,4>{1,0,0xF4,0};
    if(std::equal(action.begin(),action.end(),before.block.begin()+12))return false;
    if(readBlock()[8]!=profile)throw std::runtime_error("Perfil cambio antes de escribir.");
    writeBlock(buildButtonWrite(profile,3,action));auto after=readStableButtons(profile);auto expected=before.block;std::copy(action.begin(),action.end(),expected.begin()+12);
    if(!after.consistent||after.block!=expected||readBlock()[8]!=profile)throw std::runtime_error("Escritura intentada; D0 no coincide. No se revierte automaticamente.");
    return true;
}
bool Protocol::applySetting(const Block& snapshot,Setting setting,unsigned value){
    const auto before=readBlock();if(!dataEqual(before,snapshot)||snapshot[0]!=0xD3)throw std::runtime_error("D3 cambio desde la lectura; vuelve a leer.");
    const auto command=buildSettingWrite(before,setting,value);if(dataEqual(command,before))return false;
    const int rate=decode(before);if(io.mode()==Mode::Cable&&rate>1000)throw std::runtime_error("D3 contiene frecuencia superior a limite USB; ajustala explicitamente primero.");
    writeBlock(command);if(!dataEqual(readBlock(),command))throw std::runtime_error("Escritura intentada; D3 no coincide. No se revierte automaticamente.");
    return true;
}
bool Protocol::applyLevel(const Block& snapshot,unsigned level,unsigned dpi,unsigned rgb,bool select){
    return applyLevelXY(snapshot,level,dpi,dpi,rgb,select);
}
bool Protocol::applyLevelXY(const Block& snapshot,unsigned level,unsigned dpi,unsigned y,unsigned rgb,bool select){
    const auto profile=readBlock()[8];const auto before=readProbe(Probe::Dpi,profile);
    if(snapshot[0]!=0xD4||before[0]!=0xD4||before[1]!=profile||!dpiEqual(before,snapshot))throw std::runtime_error("D4 o perfil cambio desde la lectura; vuelve a leer.");
    const auto command=buildLevelWriteXY(before,profile,level,dpi,y,rgb,select);if(dpiEqual(before,command))return false;
    if(readBlock()[8]!=profile)throw std::runtime_error("Perfil cambio antes de escribir.");
    writeBlock(command);
    const auto after=readProbe(Probe::Dpi,profile);if(after[0]!=0xD4||!dpiEqual(after,command)||readBlock()[8]!=profile)throw std::runtime_error("Escritura intentada; D4 no coincide. No se revierte automaticamente.");
    return true;
}
bool Protocol::applyButton(unsigned profile,const Block& snapshot,unsigned slot,const ButtonAction& action){
    const auto command=buildButtonWrite(profile,slot,action);if(readBlock()[8]!=profile)throw std::runtime_error("Perfil cambio; vuelve a leer.");
    const auto before=readStableButtons(profile);if(!before.consistent||before.block!=snapshot)throw std::runtime_error("D0 cambio o es inconsistente; vuelve a leer.");
    auto expected=before.block;std::copy(action.begin(),action.end(),expected.begin()+4*slot);if(expected==before.block)return false;
    if(readBlock()[8]!=profile)throw std::runtime_error("Perfil cambio antes de escribir.");
    writeBlock(command);const auto after=readStableButtons(profile);
    if(!after.consistent||after.block!=expected||readBlock()[8]!=profile)throw std::runtime_error("Escritura intentada; D0 no coincide. No se revierte automaticamente.");
    return true;
}
std::uint32_t decodeIdentity(const Block& b){
    const auto id=std::uint32_t(b[1])|(std::uint32_t(b[2])<<8)|(std::uint32_t(b[3])<<16)|(std::uint32_t(b[4])<<24);
    if(b[0]!=0x8F||id==0||id==0xFFFFFFFFu)throw std::runtime_error("Identidad no confirmada.");
    return id;
}
unsigned decodeFirmware(const Block& b,Mode mode){
    if(!supportsFirmwareRead(mode))throw std::runtime_error("Version por receptor pendiente de validacion.");
    const unsigned offset=mode==Mode::Bluetooth?2:1;
    if(b[0]!=(mode==Mode::Bluetooth?0x77:0x80))throw std::runtime_error("Respuesta version invalida.");
    const auto version=readLe16(b,offset);
    if(version==0||version==0xFFFF)throw std::runtime_error("Version no confirmada.");
    return version;
}
Block Protocol::identity(){
    const Block request{0x8F,0,0,0,0,0,0,0x70};
    const auto b=query(request);decodeIdentity(b);return b;
}
Block Protocol::firmware(){
    if(!supportsFirmwareRead(io.mode()))throw std::runtime_error("Version por receptor pendiente de validacion.");
    const auto b=io.mode()==Mode::Bluetooth?status():query(Block{0x80,0,0,0,0,0,0,0x7F});
    decodeFirmware(b,io.mode());return b;
}
void Protocol::syncClock(unsigned y,unsigned m,unsigned d,unsigned h,unsigned min,unsigned s) { if(io.mode()!=Mode::Receiver)throw std::runtime_error("Reloj exclusivo de la base.");io.send(clockPacket(y,m,d,h,min,s)); }
}
