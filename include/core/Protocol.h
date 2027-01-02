#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>
#include <initializer_list>
#include <optional>
#include <vector>

namespace aj159apexcontrol {
using Block = std::array<std::uint8_t, 64>;
using Report = std::array<std::uint8_t, 65>;
inline constexpr unsigned DpiMin = 50, DpiMax = 42000, DpiStep = 50, SleepMaxSeconds = 3600;

constexpr bool validDpi(unsigned n) noexcept {
    return n >= DpiMin && n <= DpiMax && n % DpiStep == 0;
}

constexpr bool validSleep(unsigned n) noexcept {
    return n == 20 || (n <= SleepMaxSeconds && n % 60 == 0);
}

inline constexpr std::array<int, 7> Rates{125, 250, 500, 1000, 2000, 4000, 8000};
inline constexpr std::array<std::uint8_t, 7> Codes{8, 4, 2, 1, 0x84, 0x82, 0x81};
enum class Mode {
    Receiver,
    Cable,
    Bluetooth
};

// Capabilities confirmed for the AJ159 APEX by the GearHub USB/BLE tests.
constexpr bool supportsBattery(Mode mode) noexcept {
    return mode != Mode::Cable;
}

constexpr bool supportsRate(Mode mode) noexcept {
    return mode != Mode::Bluetooth;
}

constexpr bool supportsRate(Mode mode, int hz) noexcept {
    if (!supportsRate(mode) || (mode == Mode::Cable && hz > 1000))
        return false;
    for (int rate : Rates)
        if (rate == hz)
            return true;
    return false;
}

constexpr bool supportsFirmwareRead(Mode mode) noexcept {
    return mode != Mode::Receiver;
}

std::uint32_t decodeIdentity(const Block& b);
unsigned decodeFirmware(const Block& b, Mode mode);
using BtReport = std::array<std::uint8_t, 66>;
BtReport packBluetooth(const Report& p);
std::optional<Report> unpackBluetoothReply(const BtReport& b, std::uint8_t expected);

struct Transport {
    virtual ~Transport() = default;

    virtual Mode mode() const noexcept {
        return Mode::Receiver;
    }

    virtual void send(const Report&) = 0;
    virtual Report receive() = 0;
    virtual void delay(unsigned) = 0;
};
enum class Probe : std::uint8_t {
    Dpi = 0xD4,
    Buttons = 0xD0,
    Profile = 0x85
};
Report pack(const Block& b);
Block probeRequest(Probe probe, unsigned profile = 0);
bool looksLikeStatus(const Block& b) noexcept;
bool batteryAvailable(const Block& b) noexcept;
std::optional<unsigned> batteryPercent(Mode mode, const Block& b) noexcept;
unsigned readLe16(const Block& b, std::size_t offset);
Report clockPacket(unsigned year, unsigned month, unsigned day, unsigned hour, unsigned minute,
                   unsigned second);
int decode(const Block& b);
Block buildWrite(const Block& current, int hz);
Block buildD3Write(const Block& current, unsigned offset, unsigned value);
Block buildDpiWrite(const Block& current, unsigned profile, unsigned level, unsigned dpi);
enum class Setting {
    Debounce,
    Profile,
    Scroll,
    Ripple,
    Lod,
    Straight,
    SleepBluetooth,
    SleepReceiver,
    DoubleClick,
    ButtonToWheel,
    PowerSave
};
inline constexpr std::array<Setting, 10> GeneralFields{
    Setting::Debounce,    Setting::Profile,      Setting::Scroll,         Setting::Ripple,
    Setting::Lod,         Setting::Straight,     Setting::SleepBluetooth, Setting::SleepReceiver,
    Setting::DoubleClick, Setting::ButtonToWheel};
using GeneralValues = std::array<unsigned, GeneralFields.size()>;
using MacroBytes = std::array<std::uint8_t, 256>;
using ButtonAction = std::array<std::uint8_t, 4>;
// Physical APEX layout FP: visual keys 1–5, 8, 9; D0 matrix sra.
inline constexpr std::array<unsigned, 7> ApexButtonSlots{0, 1, 2, 3, 4, 14, 15};

constexpr bool writableButtonSlot(unsigned slot) noexcept {
    return slot <= 4 || slot == 14 || slot == 15;
}

bool hasUsableLeftClick(const Block& buttons) noexcept;
Block buildSettingWrite(const Block& current, Setting setting, unsigned value);
unsigned settingValue(const Block& current, Setting setting);
Block buildGeneralWrite(const Block& current, const GeneralValues& values);

struct DpiLevel {
    unsigned x = 0, y = 0, rgb = 0;
};

using DpiTable = std::array<DpiLevel, 8>;
DpiTable readDpiTable(const Block& current);
Block buildDpiTableWrite(const Block& current, unsigned profile, const DpiTable& levels,
                         unsigned active);
Block buildLevelWrite(const Block& current, unsigned profile, unsigned level, unsigned dpi,
                      unsigned rgb, bool select);
Block buildLevelWriteXY(const Block& current, unsigned profile, unsigned level, unsigned x,
                        unsigned y, unsigned rgb, bool select);
bool validButtonAction(const ButtonAction& action) noexcept;
ButtonAction defaultButtonAction(unsigned slot);
Block buildDpiReset(const Block& current);
GeneralValues defaultParameters(const Block& current);
Block buildButtonWrite(unsigned profile, unsigned slot, const std::array<std::uint8_t, 4>& action);

struct StableButtons {
    Block block{};
    unsigned attempts = 0;
    bool consistent = false;
};

class Protocol {
    Transport& io;
    void send(std::initializer_list<std::uint8_t> bytes);
    Block receive();
    void waitReady(bool reading);
    void route();
    Block query(const Block& request, bool legacyRoute = true);
    Block readConfig(bool legacyRoute);
    StableButtons stableButtons(unsigned profile, bool legacyRoute);
    void writeBlock(const Block& command);
    bool commitSetting(const Block& before, Setting setting, unsigned value);
    bool commitConfig(const Block& before, const Block& command, Block* verified = nullptr);
    bool commitDpi(const Block& before, const Block& command, unsigned profile,
                   Block* verified = nullptr);
    bool applyDpiCommand(const Block& snapshot, const Block& command, Block* verified);
    bool commitButton(const Block& before, const Block& command, unsigned profile, unsigned slot,
                      const ButtonAction& action);

public:
    explicit Protocol(Transport& t) : io(t) {
    }

    Block status();
    Block readBlock();
    // Experimental read-only request; raw response may be unexpected.
    Block readProbe(Probe probe, unsigned profile = 0);
    StableButtons readStableButtons(unsigned profile);
    int readRate();
    // false means the requested rate was already configured; no write.
    bool setRate(int hz);
    bool setDebounce(unsigned ms);
    bool setProfile(unsigned profile);
    bool setDpi(unsigned level, unsigned dpi);
    bool setForward(bool mute);
    // Editors use a fresh snapshot and refuse stale changes.
    bool applySetting(const Block& snapshot, Setting setting, unsigned value);
    bool applyGeneral(const Block& snapshot, const GeneralValues& values,
                      Block* verified = nullptr);
    bool applyLevel(const Block& snapshot, unsigned level, unsigned dpi, unsigned rgb, bool select);
    bool applyButton(unsigned profile, const Block& snapshot, unsigned slot,
                     const ButtonAction& action);
    // Explicit global reset. No legacy F6/FE routing, no automatic retry.
    Block factoryReset();
    bool resetButton(unsigned profile, const Block& snapshot, unsigned slot);
    bool resetDpi(const Block& snapshot, Block* verified = nullptr);
    bool resetParameters(const Block& snapshot, Block* verified = nullptr);
    void
    clearTftImages(); // AC, dedicated base only; acknowledgement is not verification of erased pixels.
    Block firmware();
    Block identity();
    bool applyDpiTable(const Block& snapshot, const DpiTable& levels, unsigned active,
                       Block* verified = nullptr);
    bool applyLevelXY(const Block& snapshot, unsigned level, unsigned x, unsigned y, unsigned rgb,
                      bool select, Block* verified = nullptr);
    void setCountdown(unsigned seconds);
    MacroBytes readMacro(unsigned slot);
    bool applyMacro(unsigned slot, const MacroBytes& snapshot, const MacroBytes& draft,
                    MacroBytes* verified = nullptr, bool allowEmpty = false);
    Block readTftVersion(); // raw AD, base only; no mouse routing
    void syncClock(unsigned year, unsigned month, unsigned day, unsigned hour, unsigned minute,
                   unsigned second);
};
}
