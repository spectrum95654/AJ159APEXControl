#include "Protocol.h"
#include "Decode.h"
#include <iostream>
#include <deque>
#include <vector>
#include <algorithm>
using namespace aj159apexcontrol;
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
template<class F> void rejects(F f){bool failed=false;try{f();}catch(const std::exception&){failed=true;}require(failed,"Expected failure");}
struct Mock:Transport{
    Mode connection=Mode::Receiver; Mode mode() const noexcept override{return connection;}
    std::deque<Report> replies; std::vector<Report> sent;std::vector<unsigned> delays;
    void send(const Report& p) override{sent.push_back(p);}
    Report receive() override{if(replies.empty())throw std::runtime_error("No simulated response");auto p=replies.front();replies.pop_front();return p;}
    void delay(unsigned ms) override{delays.push_back(ms);}
    void ready(bool reading){Block b{};b[6]=2;b[reading?0:5]=1;replies.push_back(pack(b));}
    void read(const Block& b){ready(false);ready(true);replies.push_back(pack(b));}
};
int main(){try{
    Block original{};for(std::size_t i=0;i<original.size();++i)original[i]=static_cast<std::uint8_t>(i);original[0]=0xD3;original[8]=0;original[9]=1;
    require(decode(original)==1000,"decode 1000");
    for(std::size_t i=0;i<Rates.size();++i){auto b=buildWrite(original,Rates[i]);require(b[0]==0x53&&b[9]==Codes[i],"command/rate");unsigned sum=0;for(std::size_t j=0;j<8;++j)sum+=b[j];require((sum&255)==255,"checksum");for(std::size_t j=0;j<64;++j)if(j!=0&&j!=7&&j!=9)require(b[j]==original[j],"preservation");b[0]=0xD3;require(decode(b)==Rates[i],"round trip");}
    rejects([&]{buildWrite(original,300);});auto bad=original;bad[0]=0xF7;rejects([&]{buildWrite(bad,8000);});bad=original;bad[9]=0;rejects([&]{decode(bad);});
    const auto c=clockPacket(2026,12,2,19,52,13);Report expected{};expected[1]=0x28;expected[8]=0xD7;expected[9]=7;expected[10]=0xEA;expected[11]=12;expected[12]=2;expected[13]=19;expected[14]=52;expected[15]=13;require(c==expected,"clock packet");
    Mock a; a.read(original);Protocol p(a);require(!p.setRate(1000),"no write on same rate");require(a.sent.size()==6&&a.sent[0][1]==0xF7&&a.sent[1][1]==0xF6&&a.sent[1][2]==5&&a.sent[2][1]==0xFE&&a.sent[2][2]==0x40&&a.sent[3][1]==0xD3&&a.sent[3][8]==0x2C&&a.sent[4][1]==0xF7&&a.sent[5][1]==0xFC,"read sequence");
    Mock b;b.read(original);b.ready(false);auto changed=original;changed[9]=0x81;b.read(changed);Protocol q(b);require(q.setRate(8000),"verified write");require(std::count_if(b.sent.begin(),b.sent.end(),[](const Report& r){return r[1]==0x53;})==1,"single write");require(b.sent[9]==pack(buildWrite(original,8000)),"exact write");
    Mock d;d.read(original);d.ready(false);changed[10]^=1;d.read(changed);Protocol r(d);rejects([&]{r.setRate(8000);});require(std::count_if(d.sent.begin(),d.sent.end(),[](const Report& x){return x[1]==0x53;})==1,"no stale restore");
    Mock e;e.read(bad);Protocol z(e);rejects([&]{z.setRate(8000);});require(std::none_of(e.sent.begin(),e.sent.end(),[](const Report& x){return x[1]==0x53;}),"reject unknown before write");
    Mock f;f.read(original);f.ready(false);for(int i=0;i<3;++i)f.read(original);Protocol t(f);rejects([&]{t.setRate(8000);});require(std::count_if(f.sent.begin(),f.sent.end(),[](const Report& x){return x[1]==0x53;})==1,"read retries only");
    Mock g;for(int i=0;i<5;++i)g.replies.push_back(Report{});Protocol unavailable(g);rejects([&]{unavailable.readRate();});require(g.sent.size()==5,"bounded readiness");
    for(auto probe:{Probe::Dpi,Probe::Buttons,Probe::Profile}){
        unsigned profile=probe==Probe::Profile?0:2;auto request=probeRequest(probe,profile);unsigned sum=0;for(unsigned i=0;i<8;++i)sum+=request[i];require((sum&255)==255,"probe header checksum");
        Block reply{};reply[0]=static_cast<std::uint8_t>(probe);Mock m;m.read(reply);Protocol inspector(m);require(inspector.readProbe(probe,profile)==reply,"probe response");require(m.sent.size()==6&&m.sent[3]==pack(request),"probe exact request");
    }
    Mock invalid;Protocol ip(invalid);rejects([&]{ip.readProbe(static_cast<Probe>(0x54));});rejects([&]{ip.readProbe(Probe::Dpi,8);});require(invalid.sent.empty(),"reject unapproved probe before I/O");
    Block status{};status[2]=62;status[5]=1;status[6]=2;require(batteryAvailable(status),"observed F7");status[2]=101;require(!batteryAvailable(status),"invalid battery");status[2]=61;status[5]=0;require(!batteryAvailable(status),"unavailable mouse");
    Block dpi{};dpi[8]=0xC2;dpi[9]=1;require(readLe16(dpi,8)==450,"DPI little endian");rejects([&]{readLe16(dpi,63);});
    Block d0{0x01,0x00,0xF0,0x00,0x01,0x00,0xF1,0x00,0x01,0x00,0xF2,0x00,0x00,0xE0,0xE1,0x29,
        0x01,0x00,0xF3,0x00,0x14,0x00,0x00,0x00};
    require(describeButtons(d0).find(L"Ctrl izq. + Shift izq. + Esc")!=std::wstring::npos,"D0 keyboard combination");
    auto rapid=d0;rapid[12]=0x0B;rapid[13]=4;rapid[14]=100;rapid[15]=10;
    require(describeButtons(rapid).find(L"Rapid-fire: A, intervalo 100 ms, repeticiones 10")!=std::wstring::npos,"rapid fire mapping");
    rapid[14]=255;rapid[15]=255;require(describeButtons(rapid).find(L"255 ms, repeticiones 255")!=std::wstring::npos,"rapid fire limits");
    auto mixed=d0;const std::uint8_t f7[]={0,0,0x4E,1,0,1,2,0,0};std::copy(std::begin(f7),std::end(f7),mixed.begin());
    require(batteryAvailable(mixed),"mixed F7 signature");rejects([&]{describeButtons(mixed);});
    Mock recover;recover.read(mixed);recover.read(d0);recover.read(d0);Protocol rp(recover);auto ok=rp.readStableButtons(7);
    require(ok.consistent&&ok.attempts==3&&ok.block==d0,"recover D0 after F7");
    require(std::count_if(recover.sent.begin(),recover.sent.end(),[](const Report& x){return x[1]==0xD0&&x[2]==7;})==3,"correct profile in all retries");
    Mock unstable;unstable.read(d0);unstable.read(rapid);unstable.read(d0);unstable.read(rapid);Protocol up(unstable);auto no=up.readStableButtons(0);
    require(!no.consistent&&no.attempts==4,"bounded D0 mismatch");
    Mock contaminated;for(int i=0;i<4;++i)contaminated.read(mixed);Protocol cp(contaminated);require(!cp.readStableButtons(0).consistent,"reject repeated F7");
    Block d4{0xD4,7,1,6,0,0,0,0x24,0x90,1,0x20,3,0xB0,4,0x40,6,0x60,9,0x80,0x0C,0,0,0,0,0x90,1,0x20,3,0xB0,4,0x40,6,0x60,9,0x80,0x0C,0,0,0,0,0xFF,0,0};
    auto text=describeDpi(d4,7);require(text.find(L"Nivel 1: 400 DPI | #FF0000")!=std::wstring::npos,"DPI RGB");require(text.find(L"Nivel 2: 800 DPI")!=std::wstring::npos&&text.find(L"Niveles no nulos: 6")!=std::wstring::npos,"DPI decode");
    d4[3]=8;require(describeDpi(d4,7).find(L"Niveles no nulos: 6")!=std::wstring::npos,"raw count not enabled count");rejects([&]{describeDpi(d4,0);});
    d4[2]=8;rejects([&]{describeDpi(d4,7);});
    Block d3{};d3[0]=0xD3;d3[8]=7;d3[9]=0x84;d3[10]=8;d3[12]=4;d3[0x28]=120;d3[0x2C]=60;d3[0x34]=2;d3[0x35]=1;
    auto desc=describeD3(d3);require(desc.find(L"Perfil activo: 8")!=std::wstring::npos&&desc.find(L"Suspension Bluetooth: 120 s")!=std::wstring::npos&&desc.find(L"LOD: 2 mm")!=std::wstring::npos,"D3 verified fields");
    Block profile{0x85,7};require(describeProfile(profile).find(L"8 de 8")!=std::wstring::npos,"profile 8");profile[1]=8;rejects([&]{describeProfile(profile);});
    auto bt=packBluetooth(pack(Block{0xD3,0,0,0,0,0,0,0x2C}));require(bt.size()==66&&bt[0]==6&&bt[1]==0x55&&bt[2]==0xD3&&bt[9]==0x2C,"Bluetooth envelope");
    bt=packBluetooth(pack(Block{0x77}));require(bt[0]==6&&bt[1]==0x77&&bt[2]==0,"Bluetooth status envelope");
    Block base{0xD3,0,0,0,0,0,0,0x2C,0,1,6};auto deb=buildD3Write(base,10,5);require(deb[0]==0x53&&deb[7]==0xAC&&deb[10]==5&&deb[9]==1,"debounce packet");
    auto prof=buildD3Write(base,8,7);require(prof[8]==7&&prof[7]==0xAC,"profile packet");
    auto button=buildButtonWrite(1,3,{3,0,0xE2,0});require(button[0]==0x50&&button[1]==1&&button[2]==3&&button[7]==0xAB&&button[8]==3&&button[10]==0xE2,"captured button packet");rejects([&]{buildButtonWrite(1,0,{3,0,0xE2,0});});
    d4[2]=1;auto dp=buildDpiWrite(d4,7,0,600);require(dp[0]==0x54&&readLe16(dp,8)==600&&readLe16(dp,24)==600,"DPI packet");for(unsigned i=8;i<64;++i)if(i!=8&&i!=9&&i!=24&&i!=25)require(dp[i]==d4[i],"DPI preserve");
    for(auto mode:{Mode::Cable,Mode::Bluetooth}){Mock direct;direct.connection=mode;direct.replies.push_back(pack(base));auto after=base;after[10]=5;direct.replies.push_back(pack(after));Protocol directP(direct);require(directP.setDebounce(5),"direct write");require(direct.sent.size()==3&&direct.sent[0][1]==0xD3&&direct.sent[1]==pack(deb)&&direct.sent[2][1]==0xD3,"direct sequence without FC/F7");rejects([&]{directP.setRate(8000);});require(direct.sent.size()==3,"limit before I/O");}
    std::cout<<"Protocol tests OK: clock, 7 rates, exact routing, preservation, invalid responses, no-op, bounded retries, D0 decoding and recovery, D3/D4/profile decoding.\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
