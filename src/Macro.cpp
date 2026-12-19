#include "Macro.h"
#include <algorithm>
namespace aj159apexcontrol {
namespace {
void check(Block& b){unsigned sum=0;for(unsigned i=0;i<7;++i)sum+=b[i];b[7]=static_cast<std::uint8_t>(255-(sum&255));}
bool key(unsigned k){return (k>=4&&k<=239)||(k>=240&&k<=244);}
void slotCheck(unsigned slot){if(slot>=MacroSlots)throw std::runtime_error("Slot macro: 0–19.");}
}
MacroBytes encodeMacro(const MacroDraft& draft){
    if(draft.repeats>65535)throw std::runtime_error("Repeticiones fuera de rango.");
    MacroBytes raw{};raw[0]=static_cast<std::uint8_t>(draft.repeats);raw[1]=static_cast<std::uint8_t>(draft.repeats>>8);unsigned pos=2;
    for(auto e:draft.events){
        const bool move=e.code==0xF9;
        if((!move&&!key(e.code))||e.delay>65535||(move?(e.down||e.dx< -128||e.dx>127||e.dy< -128||e.dy>127):(e.dx||e.dy)))throw std::runtime_error("Evento macro inválido.");
        // Official F9 compact delay disagrees between encoder and decoder; use extended only.
        const bool shortDelay=!move&&e.delay>0&&e.delay<=127;
        if(pos+(move?6:shortDelay?2:4)>252)throw std::runtime_error("Macro demasiado larga; máximo 252 bytes usados (más terminador).");
        raw[pos++]=static_cast<std::uint8_t>(e.code);raw[pos++]=static_cast<std::uint8_t>((e.down?128:0)|(shortDelay?e.delay:0));
        if(move){raw[pos++]=static_cast<std::uint8_t>(e.dx);raw[pos++]=static_cast<std::uint8_t>(e.dy);}
        if(!shortDelay){raw[pos++]=static_cast<std::uint8_t>(e.delay);raw[pos++]=static_cast<std::uint8_t>(e.delay>>8);}
    }
    return raw;
}
MacroDraft decodeMacro(const MacroBytes& raw){
    MacroDraft d;d.repeats=unsigned(raw[0])|(unsigned(raw[1])<<8);unsigned pos=2;
    while(pos+4<=raw.size()){
        if(std::all_of(raw.begin()+pos,raw.end(),[](auto b){return b==0;}))return d;
        const auto code=raw[pos++],flags=raw[pos++];
        if(code==0xF9){
            if(flags||pos+4>252)throw std::runtime_error("F9 compacto o truncado: formato ambiguo; se conserva sin modificar.");
            const auto signedByte=[](unsigned v){return v<128?int(v):int(v)-256;};
            const int dx=signedByte(raw[pos++]),dy=signedByte(raw[pos++]);
            const unsigned delay=unsigned(raw[pos])|(unsigned(raw[pos+1])<<8);pos+=2;
            d.events.push_back({code,false,delay,dx,dy});continue;
        }
        if(!key(code))throw std::runtime_error("Macro existente con evento no soportado; se conserva sin modificar.");
        unsigned delay=flags&127;
        if(!delay){if(pos+2>252)throw std::runtime_error("Macro truncada.");delay=unsigned(raw[pos])|(unsigned(raw[pos+1])<<8);pos+=2;}
        d.events.push_back({code,(flags&128)!=0,delay});
    }
    throw std::runtime_error("Macro sin terminador válido.");
}
Block macroReadPacket(unsigned slot,unsigned page){slotCheck(slot);if(page>=4)throw std::runtime_error("Página macro: 0–3.");Block b{};b[0]=0x96;b[1]=static_cast<std::uint8_t>(slot);b[2]=static_cast<std::uint8_t>(page);check(b);return b;}
std::vector<Block> macroWritePackets(unsigned slot,const MacroBytes& raw,bool allowEmpty){
    slotCheck(slot);const auto draft=decodeMacro(raw);if(draft.events.empty()&&(!allowEmpty||draft.repeats!=0))throw std::runtime_error("No se escriben macros vacías.");
    unsigned used=256;while(used&&raw[used-1]==0)--used;if(used>255)throw std::runtime_error("Longitud macro no representable.");
    const unsigned chunks=(std::max)(1u,(used+55)/56);std::vector<Block> result;
    for(unsigned i=0;i<chunks;++i){Block b{};b[0]=0x16;b[1]=static_cast<std::uint8_t>(slot);b[2]=static_cast<std::uint8_t>(i);b[3]=static_cast<std::uint8_t>(used);b[4]=i+1==chunks?1:0;check(b);
        std::copy_n(raw.begin()+56*i,(std::min)(56u,used-56*i),b.begin()+8);result.push_back(b);}
    return result;
}
Block countdownPacket(unsigned seconds){if(seconds<1||seconds>99)throw std::runtime_error("Cuenta regresiva: 1–99 segundos.");Block b{};b[0]=0x55;b[8]=static_cast<std::uint8_t>(seconds);check(b);return b;}
}
