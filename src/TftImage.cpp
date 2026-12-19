#include "TftImage.h"
#include <algorithm>
namespace aj159apexcontrol {
// Local GIF89a export, deterministic 3:3:2 palette. Reset LZW before 9-bit dictionary grows.
std::vector<std::uint8_t> encodeTftGif(const std::vector<TftRgb>& frames,unsigned delay){
    if(frames.empty()||frames.size()>TftMaxFrames||!delay||delay>255)throw std::runtime_error("GIF: cuadros o intervalo inválidos.");
    std::vector<std::uint8_t> out{'G','I','F','8','9','a',128,0,128,0,0xF7,0,0};
    for(unsigned i=0;i<256;++i){out.push_back(static_cast<std::uint8_t>(((i>>5)&7)*255/7));out.push_back(static_cast<std::uint8_t>(((i>>2)&7)*255/7));out.push_back(static_cast<std::uint8_t>((i&3)*255/3));}
    if(frames.size()>1){const std::uint8_t loop[]={0x21,0xFF,11,'N','E','T','S','C','A','P','E','2','.','0',3,1,0,0,0};out.insert(out.end(),std::begin(loop),std::end(loop));}
    const unsigned ticks=(std::max)(1u,(delay+5)/10);
    for(const auto& f:frames){const std::uint8_t desc[]={0x21,0xF9,4,4,static_cast<std::uint8_t>(ticks),0,0,0,0x2C,0,0,0,0,128,0,128,0,0,8};out.insert(out.end(),std::begin(desc),std::end(desc));
        std::vector<std::uint8_t> lzw;unsigned bits=0,buffer=0;auto code=[&](unsigned c){buffer|=c<<bits;bits+=9;while(bits>=8){lzw.push_back(static_cast<std::uint8_t>(buffer));buffer>>=8;bits-=8;}};
        for(unsigned i=0;i<TftWidth*TftHeight;++i){if(i%200==0)code(256);const auto k=3*i;code((f[k]&0xE0)|((f[k+1]&0xE0)>>3)|(f[k+2]>>6));}code(257);if(bits)lzw.push_back(static_cast<std::uint8_t>(buffer));
        for(size_t i=0;i<lzw.size();i+=255){const auto n=(std::min)(size_t(255),lzw.size()-i);out.push_back(static_cast<std::uint8_t>(n));out.insert(out.end(),lzw.begin()+i,lzw.begin()+i+n);}out.push_back(0);
    }out.push_back(0x3B);return out;
}
TftImagePackets buildTftFramePackets(const TftRgb& rgb,unsigned frame,unsigned count,unsigned delay,TftRect rect){
    if(!count||count>TftMaxFrames||delay>255||(count==1?(frame>=5||delay!=0):(frame>=count||delay==0)))throw std::runtime_error("Capa, fotograma o intervalo TFT inválido.");
    if(rect.left>=rect.right||rect.top>=rect.bottom||rect.right>TftWidth||rect.bottom>TftHeight)throw std::runtime_error("Rectángulo TFT inválido.");
    if(count>1&&(rect.left||rect.top||rect.right!=TftWidth||rect.bottom!=TftHeight))throw std::runtime_error("Recorte parcial únicamente estático.");
    std::vector<std::uint8_t> wire;wire.reserve((rect.right-rect.left)*(rect.bottom-rect.top)*2);
    for(unsigned x=rect.left;x<rect.right;++x)for(unsigned y=rect.top;y<rect.bottom;++y){
        const auto i=3*(y*TftWidth+x);
        const unsigned value=((unsigned(rgb[i])>>3)<<11)|((unsigned(rgb[i+1])>>2)<<5)|(unsigned(rgb[i+2])>>3);
        wire.push_back(static_cast<std::uint8_t>(value>>8));wire.push_back(static_cast<std::uint8_t>(value));
    }
    TftImagePackets result;
    auto& a=result.prepare;a[0]=0xA5;a[1]=static_cast<std::uint8_t>(frame);a[2]=static_cast<std::uint8_t>(count);a[3]=static_cast<std::uint8_t>(delay);
    const auto size=wire.size();a[4]=static_cast<std::uint8_t>(size);a[5]=static_cast<std::uint8_t>(size>>8);
    // Right/bottom are exclusive. Official numeric checksum argument 0 = BIT7.
    a[8]=static_cast<std::uint8_t>(rect.left);a[9]=static_cast<std::uint8_t>(rect.top);a[10]=static_cast<std::uint8_t>(rect.right);a[11]=static_cast<std::uint8_t>(rect.bottom);a[16]=static_cast<std::uint8_t>(size>>16);a[17]=static_cast<std::uint8_t>(size>>24);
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
void uploadTft(Transport& io,const std::vector<TftRgb>& frames,unsigned layer,unsigned delay,void(*progress)(void*,unsigned,unsigned),void* context,TftRect rect){
    if(io.mode()!=Mode::Receiver||frames.empty()||frames.size()>TftMaxFrames||layer>=5||(frames.size()>1&&(layer!=0||delay<1||delay>255)))throw std::runtime_error("Transferencia TFT inválida: base directa, 1–194 cuadros; GIF usa capa 1.");
    const auto count=static_cast<unsigned>(frames.size());
    // One A5 handshake for the entire GIF, as in drawFrameToKeyboardGIF.
    const auto first=buildTftFramePackets(frames[0],count==1?layer:0,count,count==1?0:delay,rect);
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
