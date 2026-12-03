#include "Protocol.h"
#include <algorithm>
#include <string>
namespace aj159apexcontrol {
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
    b[7]=static_cast<std::uint8_t>(255-((b[0]+b[1])&255)); return b;
}
bool looksLikeStatus(const Block& b) noexcept {
    return (b[0]==0||b[0]==1)&&b[1]==0&&b[2]<=100&&b[4]==0&&b[5]==1&&(b[6]==2||b[6]==3);
}
bool batteryAvailable(const Block& b) noexcept {
    return b[0]==0 && b[1]==0 && b[2]<=100 && b[4]==0 && b[5]==1 && (b[6]==2 || b[6]==3);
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
    unsigned sum=0; for(std::size_t i=0;i<7;++i) sum+=b[i]; b[7]=static_cast<std::uint8_t>(255-(sum&255)); return b;
}
namespace {
void checksum(Block& b) { unsigned s=0;for(unsigned i=0;i<7;++i)s+=b[i];b[7]=static_cast<std::uint8_t>(255-(s&255)); }
}
Block buildD3Write(const Block& current,unsigned offset,unsigned value){
    if(current[0]!=0xD3||current[8]>7)throw std::runtime_error("D3 invalido.");
    if(!((offset==8&&value<=7)||(offset==10&&value>=1&&value<=10)))throw std::runtime_error("Parametro D3 no autorizado.");
    Block b=current;b[0]=0x53;b[offset]=static_cast<std::uint8_t>(value);checksum(b);return b;
}
Block buildDpiWrite(const Block& current,unsigned profile,unsigned level,unsigned dpi){
    if(profile>7||current[0]!=0xD4||current[1]!=profile||current[2]>7||level>=8||dpi==0||dpi>65535)throw std::runtime_error("D4 o DPI invalido.");
    if(!readLe16(current,8+2*level)||readLe16(current,8+2*level)!=readLe16(current,24+2*level))throw std::runtime_error("Nivel deshabilitado o tablas DPI distintas.");
    Block b=current;b[0]=0x54;for(unsigned o:{8u+2*level,24u+2*level}){b[o]=static_cast<std::uint8_t>(dpi);b[o+1]=static_cast<std::uint8_t>(dpi>>8);}checksum(b);return b;
}
Block buildButtonWrite(unsigned profile,unsigned slot,const std::array<std::uint8_t,4>& action){
    if(profile>7||slot!=3)throw std::runtime_error("Solo lateral delantero validado para escritura de prueba.");
    Block b{};b[0]=0x50;b[1]=static_cast<std::uint8_t>(profile);b[2]=static_cast<std::uint8_t>(slot);std::copy(action.begin(),action.end(),b.begin()+8);checksum(b);return b;
}
void Protocol::send(std::initializer_list<std::uint8_t> bytes) { Block b{}; if(bytes.size()>b.size()) throw std::runtime_error("Paquete demasiado largo."); std::copy(bytes.begin(),bytes.end(),b.begin()); io.send(pack(b)); }
Block Protocol::receive() { const auto p=io.receive(); if(p[0]!=0) throw std::runtime_error("Report ID inesperado."); Block b{}; std::copy(p.begin()+1,p.end(),b.begin()); return b; }
Block Protocol::status() { if(io.mode()==Mode::Bluetooth){send({0x77});return receive();} if(io.mode()==Mode::Cable)throw std::runtime_error("Bateria USB no validada.");io.delay(10); send({0xF7}); io.delay(10); return receive(); }
void Protocol::waitReady(bool reading) {
    for(int n=0;n<5;++n) { io.delay(100); const auto b=status(); if((b[6]==2||b[6]==3)&&b[4]==0&&(reading?b[0]==1:b[5]==1)) return; }
    throw std::runtime_error(reading?"No se recibio confirmacion de lectura. Mueve el mouse e intenta de nuevo.":"Mouse no disponible. Enciendelo en modo 2.4G y muevelo.");
}
void Protocol::route() { waitReady(false); io.delay(10); send({0xF6,0x05}); io.delay(10); send({0xFE,0x40}); io.delay(10); }
Block Protocol::query(const Block& request){
    if(io.mode()==Mode::Receiver){route();io.send(pack(request));io.delay(10);waitReady(true);io.delay(10);send({0xFC});io.delay(10);}
    else {io.send(pack(request));if(io.mode()==Mode::Cable)io.delay(30);}
    return receive();
}
Block Protocol::readBlock() { Block request{0xD3,0,0,0,0,0,0,0x2C};auto b=query(request); if(b[0]!=0xD3||b[8]>7) throw std::runtime_error("Respuesta D3 invalida o perfil fuera de rango."); return b; }
Block Protocol::readProbe(Probe probe,unsigned profile) {
    const auto request=probeRequest(probe,profile); // validate before I/O
    if(probe==Probe::Profile&&io.mode()!=Mode::Receiver)throw std::runtime_error("85 no validado en este transporte; usa D3.");
    return query(request);
}
StableButtons Protocol::readStableButtons(unsigned profile){
    StableButtons result{};Block previous{};bool have=false;
    for(unsigned i=0;i<4;++i){
        result.block=readProbe(Probe::Buttons,profile);++result.attempts;
        if(looksLikeStatus(result.block)||std::all_of(result.block.begin(),result.block.end(),[](auto v){return v==0;})){have=false;continue;}
        if(have&&previous==result.block){result.consistent=true;return result;}
        previous=result.block;have=true;
    }return result;
}
int Protocol::readRate() { return decode(readBlock()); }
bool Protocol::setRate(int hz) {
    encode(hz);if(io.mode()==Mode::Bluetooth||(io.mode()==Mode::Cable&&hz>1000))throw std::runtime_error("Frecuencia no habilitada en este transporte."); const auto before=readBlock(); if(decode(before)==hz) return false;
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
    writeBlock(command);const auto after=readBlock();for(unsigned i=8;i<64;++i)if(after[i]!=(i==offset?value:before[i]))throw std::runtime_error("Escritura intentada; D3 no coincide. No se revierte automaticamente.");return true;
}
bool Protocol::setDebounce(unsigned ms){return setD3Field(10,ms);}
bool Protocol::setProfile(unsigned profile){return setD3Field(8,profile);}
bool Protocol::setDpi(unsigned level,unsigned dpi){
    const auto profile=readBlock()[8];const auto before=readProbe(Probe::Dpi,profile);const auto command=buildDpiWrite(before,profile,level,dpi);if(readLe16(before,8+2*level)==dpi)return false;
    if(readBlock()[8]!=profile)throw std::runtime_error("Perfil cambio antes de escribir.");writeBlock(command);const auto after=readProbe(Probe::Dpi,profile);
    if(after[0]!=0xD4||after[1]!=profile||!std::equal(after.begin()+2,after.begin()+7,command.begin()+2)||!std::equal(after.begin()+8,after.end(),command.begin()+8))throw std::runtime_error("Escritura intentada; D4 no coincide. No se revierte automaticamente.");return true;
}
bool Protocol::setForward(bool mute){
    const auto profile=readBlock()[8];const auto before=readStableButtons(profile);if(!before.consistent)throw std::runtime_error("D0 inconsistente; escritura cancelada.");
    const std::array<std::uint8_t,4> action=mute?std::array<std::uint8_t,4>{3,0,0xE2,0}:std::array<std::uint8_t,4>{1,0,0xF4,0};
    if(std::equal(action.begin(),action.end(),before.block.begin()+12))return false;
    if(readBlock()[8]!=profile)throw std::runtime_error("Perfil cambio antes de escribir.");writeBlock(buildButtonWrite(profile,3,action));auto after=readStableButtons(profile);auto expected=before.block;std::copy(action.begin(),action.end(),expected.begin()+12);
    if(!after.consistent||after.block!=expected||readBlock()[8]!=profile)throw std::runtime_error("Escritura intentada; D0 no coincide. No se revierte automaticamente.");return true;
}
Block Protocol::firmware(){if(io.mode()==Mode::Bluetooth)return status();return query(Block{0x80,0,0,0,0,0,0,0x7F});}
void Protocol::syncClock(unsigned y,unsigned m,unsigned d,unsigned h,unsigned min,unsigned s) { if(io.mode()!=Mode::Receiver)throw std::runtime_error("Reloj exclusivo de la base.");io.send(clockPacket(y,m,d,h,min,s)); }
}
