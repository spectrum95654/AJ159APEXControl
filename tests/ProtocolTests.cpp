#include "Protocol.h"
#include <iostream>
#include <deque>
#include <vector>
#include <algorithm>
using namespace aj159apexcontrol;
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
template<class F> void rejects(F f){bool failed=false;try{f();}catch(const std::exception&){failed=true;}require(failed,"Expected failure");}
struct Mock:Transport{
    std::deque<Report> replies; std::vector<Report> sent;std::vector<unsigned> delays;
    void send(const Report& p) override{sent.push_back(p);}
    Report receive() override{if(replies.empty())throw std::runtime_error("No simulated response");auto p=replies.front();replies.pop_front();return p;}
    void delay(unsigned ms) override{delays.push_back(ms);}
    void ready(bool reading){Block b{};b[6]=2;b[reading?0:5]=1;replies.push_back(pack(b));}
    void read(const Block& b){ready(false);ready(true);replies.push_back(pack(b));}
};
int main(){try{
    Block original{};for(std::size_t i=0;i<original.size();++i)original[i]=static_cast<std::uint8_t>(i);original[0]=0xD3;original[9]=1;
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
    std::cout<<"Protocol tests OK: clock, 7 rates, exact routing, preservation, invalid responses, no-op, bounded retries.\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
