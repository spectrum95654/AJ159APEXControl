#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>
#include <initializer_list>
namespace aj159apexcontrol {
using Block = std::array<std::uint8_t,64>;
using Report = std::array<std::uint8_t,65>;
inline constexpr std::array<int,7> Rates{125,250,500,1000,2000,4000,8000};
inline constexpr std::array<std::uint8_t,7> Codes{8,4,2,1,0x84,0x82,0x81};
struct Transport {
    virtual ~Transport() = default;
    virtual void send(const Report&)=0;
    virtual Report receive()=0;
    virtual void delay(unsigned)=0;
};
enum class Probe : std::uint8_t { Dpi=0xD4, Buttons=0xD0, Profile=0x85 };
Report pack(const Block& b);
Block probeRequest(Probe probe,unsigned profile=0);
bool looksLikeStatus(const Block& b) noexcept;
bool batteryAvailable(const Block& b) noexcept;
unsigned readLe16(const Block& b,std::size_t offset);
Report clockPacket(unsigned year,unsigned month,unsigned day,unsigned hour,unsigned minute,unsigned second);
int decode(const Block& b);
Block buildWrite(const Block& current,int hz);
struct StableButtons { Block block{}; unsigned attempts=0; bool consistent=false; };
class Protocol {
    Transport& io;
    void send(std::initializer_list<std::uint8_t> bytes);
    Block receive();
    void waitReady(bool reading);
    void route();
public:
    explicit Protocol(Transport& t):io(t){}
    Block status();
    Block readBlock();
    // Experimental read-only request; raw response may be unexpected.
    Block readProbe(Probe probe,unsigned profile=0);
    StableButtons readStableButtons(unsigned profile);
    int readRate();
    // false means the requested rate was already configured; no write.
    bool setRate(int hz);
    void syncClock(unsigned year,unsigned month,unsigned day,unsigned hour,unsigned minute,unsigned second);
};
}
