#include "TftImage.h"
#include <algorithm>
namespace aj159apexcontrol {
TftImagePackets buildTftFramePackets(const TftRgb& rgb,unsigned frame,unsigned count,unsigned delay){
    if(!count||count>TftMaxFrames||delay>255||(count==1?(frame>=5||delay!=0):(frame>=count||delay==0)))throw std::runtime_error("Capa, fotograma o intervalo TFT inválido.");
    std::vector<std::uint8_t> wire;wire.reserve(TftWidth*TftHeight*2);
    for(unsigned x=0;x<TftWidth;++x)for(unsigned y=0;y<TftHeight;++y){
        const auto i=3*(y*TftWidth+x);
        const unsigned value=((unsigned(rgb[i])>>3)<<11)|((unsigned(rgb[i+1])>>2)<<5)|(unsigned(rgb[i+2])>>3);
        wire.push_back(static_cast<std::uint8_t>(value>>8));wire.push_back(static_cast<std::uint8_t>(value));
    }
    TftImagePackets result;
    auto& a=result.prepare;a[0]=0xA5;a[1]=static_cast<std::uint8_t>(frame);a[2]=static_cast<std::uint8_t>(count);a[3]=static_cast<std::uint8_t>(delay);
    const auto size=wire.size();a[4]=static_cast<std::uint8_t>(size);a[5]=static_cast<std::uint8_t>(size>>8);
    // Right/bottom are exclusive. Official numeric checksum argument 0 = BIT7.
    a[10]=TftWidth;a[11]=TftHeight;a[16]=static_cast<std::uint8_t>(size>>16);a[17]=static_cast<std::uint8_t>(size>>24);
    unsigned prepSum=0;for(unsigned i=0;i<7;++i)prepSum+=a[i];a[7]=static_cast<std::uint8_t>(255-(prepSum&255));
    for(std::size_t off=0,index=0;off<size;off+=56,++index){
        Block b{};b[0]=0x25;b[1]=a[1];b[2]=a[2];b[3]=a[3];
        b[4]=static_cast<std::uint8_t>(index);b[5]=static_cast<std::uint8_t>(index>>8);
        const auto len=(std::min)(std::size_t(56),size-off);b[6]=static_cast<std::uint8_t>(len);
        unsigned sum=0;for(unsigned i=0;i<7;++i)sum+=b[i];b[7]=static_cast<std::uint8_t>(255-(sum&255));
        std::copy_n(wire.begin()+off,len,b.begin()+8);result.data.push_back(b);
    }
    return result;
}
TftImagePackets buildTftImagePackets(const TftRgb& rgb,unsigned layerIndex){return buildTftFramePackets(rgb,layerIndex,1,0);}
void uploadTft(Transport& io,const std::vector<TftRgb>& frames,unsigned layer,unsigned delay,void(*progress)(void*,unsigned,unsigned),void* context){
    if(io.mode()!=Mode::Receiver||frames.empty()||frames.size()>TftMaxFrames||layer>=5||(frames.size()>1&&(layer!=0||delay<1||delay>255)))throw std::runtime_error("Transferencia TFT inválida: base directa, 1–194 cuadros; GIF usa capa 1.");
    const auto count=static_cast<unsigned>(frames.size());
    // One A5 handshake for the entire GIF, as in drawFrameToKeyboardGIF.
    const auto first=buildTftFramePackets(frames[0],count==1?layer:0,count,count==1?0:delay);
    bool ready=false;
    for(unsigned attempt=0;attempt<11;++attempt){
        io.send(pack(first.prepare));io.delay(100);
        const auto ack=io.receive();Block b{};std::copy(ack.begin()+1,ack.end(),b.begin());
        if(ack[0]!=0||b==first.prepare||b[0]!=0xA5)throw std::runtime_error("A5: respuesta sin identidad válida; no se envían píxeles.");
        if(b[1]==1){ready=true;break;}
        if(b[1]!=0)throw std::runtime_error("A5 rechazado por la base.");
        io.delay(100);
    }
    if(!ready)throw std::runtime_error("A5 no confirmó preparación; no se enviaron píxeles.");
    io.delay(100);
    for(unsigned i=0;i<count;++i){
        auto packets=i==0?first:buildTftFramePackets(frames[i],i,count,delay);
        for(const auto& b:packets.data){io.delay(3);io.send(pack(b));}
        if(progress)progress(context,i+1,count);
    }
    io.delay(500); // no documented image readback; caller must not claim verification
}
}
