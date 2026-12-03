#include "Protocol.h"
#include <algorithm>
#include <string>
namespace aj159apexcontrol {
static std::uint8_t encode(int hz) {
    for (std::size_t i=0;i<Rates.size();++i) if(Rates[i]==hz) return Codes[i];
    throw std::runtime_error("Frecuencia no admitida.");
}
Report pack(const Block& b) { Report p{}; std::copy(b.begin(),b.end(),p.begin()+1); return p; }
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
void Protocol::send(std::initializer_list<std::uint8_t> bytes) { Block b{}; if(bytes.size()>b.size()) throw std::runtime_error("Paquete demasiado largo."); std::copy(bytes.begin(),bytes.end(),b.begin()); io.send(pack(b)); }
Block Protocol::receive() { const auto p=io.receive(); if(p[0]!=0) throw std::runtime_error("Report ID inesperado."); Block b{}; std::copy(p.begin()+1,p.end(),b.begin()); return b; }
Block Protocol::status() { io.delay(10); send({0xF7}); io.delay(10); return receive(); }
void Protocol::waitReady(bool reading) {
    for(int n=0;n<5;++n) { io.delay(100); const auto b=status(); if((b[6]==2||b[6]==3)&&b[4]==0&&(reading?b[0]==1:b[5]==1)) return; }
    throw std::runtime_error(reading?"No se recibio confirmacion de lectura. Mueve el mouse e intenta de nuevo.":"Mouse no disponible. Enciendelo en modo 2.4G y muevelo.");
}
void Protocol::route() { waitReady(false); io.delay(10); send({0xF6,0x05}); io.delay(10); send({0xFE,0x40}); io.delay(10); }
Block Protocol::readBlock() { route(); send({0xD3,0,0,0,0,0,0,0x2C}); io.delay(10); waitReady(true); io.delay(10); send({0xFC}); io.delay(10); auto b=receive(); if(b[0]!=0xD3||b[8]>7) throw std::runtime_error("Respuesta D3 invalida o perfil fuera de rango."); return b; }
Block Protocol::readProbe(Probe probe,unsigned profile) {
    const auto request=probeRequest(probe,profile); // validate before I/O
    route(); io.send(pack(request)); io.delay(10); waitReady(true);
    io.delay(10); send({0xFC}); io.delay(10); return receive();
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
    encode(hz); const auto before=readBlock(); if(decode(before)==hz) return false;
    const auto command=buildWrite(before,hz); route();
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
void Protocol::syncClock(unsigned y,unsigned m,unsigned d,unsigned h,unsigned min,unsigned s) { io.send(clockPacket(y,m,d,h,min,s)); }
}
