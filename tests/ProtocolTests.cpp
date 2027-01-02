#include "core/Protocol.h"
#include "core/TftImage.h"
#include "core/Macro.h"
#include "core/ProfileBackup.h"
#include "core/Decode.h"
#include "device/DeviceManager.h"
#include <iostream>
#include <deque>
#include <vector>
#include <algorithm>
using namespace aj159apexcontrol;

void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}

template <class F> void rejects(F f) {
    bool failed = false;
    try {
        f();
    } catch (const std::exception&) {
        failed = true;
    }
    require(failed, "Expected failure");
}

struct Mock : Transport {
    Mode connection = Mode::Receiver;

    Mode mode() const noexcept override {
        return connection;
    }

    std::deque<Report> replies;
    std::vector<Report> sent;
    std::vector<unsigned> delays;

    void send(const Report& p) override {
        sent.push_back(p);
    }

    Report receive() override {
        if (replies.empty())
            throw std::runtime_error("No simulated response");
        auto p = replies.front();
        replies.pop_front();
        return p;
    }

    void delay(unsigned ms) override {
        delays.push_back(ms);
    }

    void ready(bool reading) {
        Block b{};
        b[6] = 2;
        b[reading ? 0 : 5] = 1;
        replies.push_back(pack(b));
    }

    void read(const Block& b) {
        ready(false);
        ready(true);
        replies.push_back(pack(b));
    }
};

int main() {
    try {
        {
            MacroDraft d{1,
                         {{0xF9, false, 100, -128, 127},
                          {0xF9, false, 65535, 127, -1},
                          {4, true, 10},
                          {4, false, 0}}};
            auto raw = encodeMacro(d);
            require(raw[2] == 0xF9 && raw[3] == 0 && raw[4] == 128 && raw[5] == 127 &&
                        raw[6] == 100 && raw[7] == 0,
                    "F9 extended wire format");
            require(decodeMacro(raw) == d, "F9 signed round trip");
            auto compact = raw;
            compact[3] = 20;
            rejects([&] {
                decodeMacro(compact);
            });
            d.events[0].dx = 128;
            rejects([&] {
                encodeMacro(d);
            });
            auto empty = macroWritePackets(0, MacroBytes{}, true);
            require(empty.size() == 1 && empty[0][0] == 0x16 && empty[0][3] == 0 &&
                        empty[0][4] == 1,
                    "explicit empty slot official header");
        }
        {
            TftRgb f{};
            f[3 * (3 * 128 + 2)] = 255;
            f[3 * (4 * 128 + 2) + 1] = 255;
            auto part = buildTftFramePackets(f, 2, 1, 0, {2, 3, 4, 5});
            require(part.prepare[4] == 8 && part.prepare[8] == 2 && part.prepare[9] == 3 &&
                        part.prepare[10] == 4 && part.prepare[11] == 5,
                    "TFT exclusive rectangle and length");
            require(part.data.size() == 1 && part.data[0][6] == 8 && part.data[0][8] == 0xF8 &&
                        part.data[0][10] == 0x07 && part.data[0][11] == 0xE0,
                    "TFT partial column order");
            rejects([&] {
                buildTftFramePackets(f, 0, 1, 0, {4, 4, 4, 5});
            });
            rejects([&] {
                buildTftFramePackets(f, 0, 2, 50, {0, 0, 64, 64});
            });
            Mock m;
            m.replies.push_back(pack(Block{0xA5, 1}));
            uploadTft(m, {f}, 2, 0, nullptr, nullptr, {2, 3, 4, 5});
            require(m.sent.size() == 2 && m.sent[0] == pack(part.prepare) &&
                        m.sent[1] == pack(part.data[0]),
                    "TFT partial actual simulated send");
            auto gif = encodeTftGif({f, f}, 50);
            require(gif[0] == 'G' && gif[5] == 'a' && gif.back() == 0x3B, "GIF89a export");
            rejects([&] {
                encodeTftGif({}, 50);
            });
        }
        {
            Block b{0xD3};
            b[12] = 0xA4;
            auto c = buildSettingWrite(b, Setting::PowerSave, 1);
            require(c[12] == 0xB4 && b[12] == 0xA4, "PowerSave preserves other bits");
            rejects([&] {
                buildSettingWrite(b, Setting::PowerSave, 2);
            });
        }
        {
            ProfileBackup b;
            b.active = 3;
            for (unsigned i = 0; i < 8; ++i) {
                auto& p = b.profiles[i];
                p.general[0] = 0xD3;
                p.general[8] = static_cast<uint8_t>(i);
                p.general[9] = 1;
                p.dpi[0] = 0xD4;
                p.dpi[1] = static_cast<uint8_t>(i);
                p.dpi[3] = 6;
                p.dpi[8] = p.dpi[24] = 50;
                for (auto slot : ApexButtonSlots) {
                    auto a = defaultButtonAction(slot);
                    std::copy(a.begin(), a.end(), p.buttons.begin() + 4 * slot);
                }
            }
            b.macros[0] = encodeMacro({1, {{4, true, 100}, {4, false, 10}}});
            auto one = serializeSingleProfile(b.profiles[3]);
            require(deserializeSingleProfile(one).general == b.profiles[3].general,
                    "AJF round trip");
            auto bytes = serializeProfileBackup(b);
            auto out = deserializeProfileBackup(bytes);
            require(out.active == 3 && out.profiles[7].dpi == b.profiles[7].dpi &&
                        out.macros[0] == b.macros[0],
                    "AJB backup round trip");
            auto truncated = bytes;
            truncated.pop_back();
            rejects([&] {
                deserializeProfileBackup(truncated);
            });
            auto bad = bytes;
            bad[4] = 8;
            rejects([&] {
                deserializeProfileBackup(bad);
            });
            b.profiles[0].buttons.fill(0);
            rejects([&] {
                serializeProfileBackup(b);
            });
        }
        Devices devices;
        unsigned calls = 0;
        chooseDevice(devices, [&](Mode) {
            ++calls;
            return true;
        });
        require(!devices.active && calls == 0, "no interface means no probe");
        devices.rate = 8000;
        devices.battery = 99;
        devices.lod = 1;
        devices.dpi = DpiAxes{800, 1200};
        devices.count = {1, 1, 1};
        chooseDevice(devices, [&](Mode) {
            ++calls;
            return true;
        });
        require(!devices.rate && !devices.battery && !devices.lod && !devices.dpi,
                "discard previous transport data");
        require(devices.active == Mode::Cable && calls == 1 && devices.base(),
                "USB priority and independent base");
        calls = 0;
        chooseDevice(devices, [&](Mode mode) {
            ++calls;
            return mode == Mode::Bluetooth;
        });
        require(devices.active == Mode::Bluetooth && calls == 3,
                "fallback to responsive Bluetooth");
        devices.count = {1, 0, 0};
        chooseDevice(devices, [](Mode) {
            return false;
        });
        require(!devices.active && devices.base(), "base without mouse");
        devices.count = {1, 2, 1};
        calls = 0;
        chooseDevice(devices, [&](Mode) {
            ++calls;
            return true;
        });
        require(devices.ambiguous && !devices.active && calls == 0,
                "ambiguous automatic selection refused");
        // Header information must come from the active level, never from a stale profile or echo.
        Block summaryD3{0xD3};
        summaryD3[0x34] = 0;
        require(activeLod(summaryD3) == 0, "valid LOD 0.7 mm");
        summaryD3[0x34] = 2;
        require(activeLod(summaryD3) == 2, "valid LOD 2 mm");
        summaryD3[0x34] = 3;
        require(!activeLod(summaryD3), "unknown LOD omitted");
        require(!activeLod(Block{0xD3, 0, 0, 0, 0, 0, 0, 0x2C}), "D3 echo omitted");
        Block summaryD4{0xD4, 2, 7, 8};
        summaryD4[22] = 0xE0;
        summaryD4[23] = 0x15;
        summaryD4[38] = 0x00;
        summaryD4[39] = 0x19;
        auto axes = activeDpi(summaryD4, 2);
        require(axes && axes->x == 5600 && axes->y == 6400, "active DPI level 8 independent axes");
        require(!activeDpi(summaryD4, 1), "wrong DPI profile omitted");
        require(!activeDpi(probeRequest(Probe::Dpi, 2), 2), "D4 echo omitted");
        summaryD4[38] = summaryD4[39] = 0;
        require(!activeDpi(summaryD4, 2), "disabled active DPI omitted");
        summaryD4[2] = 8;
        require(!activeDpi(summaryD4, 2), "invalid DPI level omitted");
        for (auto mode : {Mode::Cable, Mode::Receiver, Mode::Bluetooth}) {
            require(supportsBattery(mode) == (mode != Mode::Cable), "battery capability");
            require(supportsRate(mode) == (mode != Mode::Bluetooth), "rate capability");
            for (int hz : Rates)
                require(supportsRate(mode, hz) ==
                            (mode == Mode::Receiver || (mode == Mode::Cable && hz <= 1000)),
                        "rate matrix");
            require(!supportsRate(mode, 300), "unknown rate denied");
            Mock m;
            m.connection = mode;
            Protocol pr(m);
            if (mode == Mode::Cable) {
                rejects([&] {
                    pr.status();
                });
                rejects([&] {
                    pr.setRate(2000);
                });
            }
            if (mode == Mode::Bluetooth) {
                rejects([&] {
                    pr.readRate();
                });
                for (int hz : Rates)
                    rejects([&] {
                        pr.setRate(hz);
                    });
            }
            if (mode == Mode::Receiver)
                rejects([&] {
                    pr.firmware();
                });
            require(m.sent.empty(), "unsupported operation sends nothing");
        }
        // Firmware decoding remains a candidate, not proof of physical compatibility.
        require(decodeIdentity(Block{0x8F, 0xDB, 0x06}) == 1755, "identity little endian");
        rejects([&] {
            decodeIdentity(Block{0x8F});
        });
        rejects([&] {
            decodeIdentity(Block{0x8F, 255, 255, 255, 255});
        });
        require(decodeFirmware(Block{0x80, 2, 3}, Mode::Cable) == 0x0302, "USB version");
        require(decodeFirmware(Block{0x77, 80, 2, 3}, Mode::Bluetooth) == 0x0302,
                "BLE version candidate");
        rejects([&] {
            decodeFirmware(Block{0x80, 0, 0}, Mode::Cable);
        });
        rejects([&] {
            decodeFirmware(Block{0x80, 255, 255}, Mode::Cable);
        });
        rejects([&] {
            decodeFirmware(Block{0x77, 80, 0, 0}, Mode::Bluetooth);
        });
        {
            Mock m;
            m.connection = Mode::Cable;
            m.replies.push_back(pack(Block{0xD3, 0, 0, 0, 0, 0, 0, 0x2C}));
            Protocol pr(m);
            rejects([&] {
                pr.readBlock();
            });
        }
        {
            Mock m;
            m.connection = Mode::Cable;
            const Block answer{0x80, 2, 3};
            m.replies.push_back(pack(answer));
            Protocol pr(m);
            require(pr.firmware() == answer && m.sent.size() == 1 &&
                        m.sent[0] == pack(Block{0x80, 0, 0, 0, 0, 0, 0, 0x7F}),
                    "USB firmware exact query");
            m.replies.push_back(m.sent[0]);
            rejects([&] {
                pr.firmware();
            });
        }
        {
            Mock m;
            m.connection = Mode::Bluetooth;
            const Block answer{0x77, 80, 2, 3};
            m.replies.push_back(pack(answer));
            Protocol pr(m);
            require(pr.firmware() == answer && m.sent.size() == 1 && m.sent[0] == pack(Block{0x77}),
                    "BLE firmware uses existing battery query");
        }
        {
            Mock m;
            m.connection = Mode::Bluetooth;
            Block before{0xD3, 0, 0, 0, 0, 0, 0, 0x2C, 0, 0, 6};
            auto after = before;
            after[10] = 5;
            m.replies.push_back(pack(before));
            m.replies.push_back(pack(after));
            Protocol p(m);
            require(p.setDebounce(5) && m.sent[1][10] == 0,
                    "BLE D3 preserves unknown polling rate");
        }
        Block original{};
        for (std::size_t i = 0; i < original.size(); ++i)
            original[i] = static_cast<std::uint8_t>(i);
        original[0] = 0xD3;
        original[8] = 0;
        original[9] = 1;
        require(decode(original) == 1000, "decode 1000");
        for (std::size_t i = 0; i < Rates.size(); ++i) {
            auto b = buildWrite(original, Rates[i]);
            require(b[0] == 0x53 && b[9] == Codes[i], "command/rate");
            unsigned sum = 0;
            for (std::size_t j = 0; j < 8; ++j)
                sum += b[j];
            require((sum & 255) == 255, "checksum");
            for (std::size_t j = 0; j < 64; ++j)
                if (j != 0 && j != 7 && j != 9)
                    require(b[j] == original[j], "preservation");
            b[0] = 0xD3;
            require(decode(b) == Rates[i], "round trip");
        }
        rejects([&] {
            buildWrite(original, 300);
        });
        auto bad = original;
        bad[0] = 0xF7;
        rejects([&] {
            buildWrite(bad, 8000);
        });
        bad = original;
        bad[9] = 0;
        rejects([&] {
            decode(bad);
        });
        const auto c = clockPacket(2026, 12, 2, 19, 52, 13);
        Report expected{};
        expected[1] = 0x28;
        expected[8] = 0xD7;
        expected[9] = 7;
        expected[10] = 0xEA;
        expected[11] = 12;
        expected[12] = 2;
        expected[13] = 19;
        expected[14] = 52;
        expected[15] = 13;
        require(c == expected, "clock packet");
        {
            Mock m;
            Protocol tft(m);
            const Block response{0xAD, 0x34, 0x12, 0x78, 0x56};
            m.replies.push_back(pack(response));
            require(tft.readTftVersion() == response &&
                        m.sent == std::vector<Report>{pack(Block{0xAD, 0, 0, 0, 0, 0, 0, 0x52})},
                    "TFT raw read exact request");
            require(readLe16(response, 1) == 0x1234 && readLe16(response, 3) == 0x5678,
                    "TFT versions little endian");
            m.replies.push_back(m.sent[0]);
            rejects([&] {
                tft.readTftVersion();
            });
            m.replies.push_back(pack(Block{0xAD}));
            rejects([&] {
                tft.readTftVersion();
            });
        }
        for (auto mode : {Mode::Cable, Mode::Bluetooth}) {
            Mock m;
            m.connection = mode;
            Protocol p(m);
            rejects([&] {
                p.readTftVersion();
            });
            require(m.sent.empty(), "TFT no mouse transport");
        }
        {
            TftRgb pixels{};
            pixels[0] = 255;
            pixels[3] = 255;
            pixels[4] = 255;
            pixels[5] = 255;
            pixels[128 * 3 + 1] = 255;
            const auto tft = buildTftImagePackets(pixels, 4);
            require(tft.prepare == Block{0xA5, 4, 1, 0, 0, 128, 0, 0xD5, 0, 0, 128, 128},
                    "TFT full rectangle prepare");
            require(tft.data.size() == 586, "TFT chunk count");
            require(tft.data.front()[8] == 0xF8 && tft.data.front()[9] == 0 &&
                        tft.data.front()[10] == 7 && tft.data.front()[11] == 0xE0,
                    "TFT column major and RGB565 BE");
            require(tft.data[4][8 + 32] == 0xFF && tft.data[4][8 + 33] == 0xFF, "TFT next column");
            require(tft.data.back()[4] == 0x49 && tft.data.back()[5] == 2 &&
                        tft.data.back()[6] == 8,
                    "TFT final chunk index and length");
            for (auto& chunk : tft.data) {
                unsigned sum = 0;
                for (unsigned i = 0; i < 8; ++i)
                    sum += chunk[i];
                require((sum & 255) == 255, "TFT checksum");
            }
            rejects([&] {
                buildTftImagePackets(pixels, 5);
            });
            require(buildTftFramePackets(pixels, 193, 194, 50).prepare[2] == 194,
                    "APEX maximum GIF frames");
            rejects([&] {
                buildTftFramePackets(pixels, 194, 195, 50);
            });
        }
        {
            TftRgb image{};
            std::vector<TftRgb> frames{image, image};
            Mock m;
            m.replies.push_back(pack(Block{0xA5, 0}));
            m.replies.push_back(pack(Block{0xA5, 1}));
            uploadTft(m, frames, 0, 50);
            require(m.sent.size() == 2 + 2 * 586,
                    "TFT GIF one preparation (busy retry), two frames");
            require(m.sent[2][1] == 0x25 && m.sent[2][2] == 0 && m.sent[2][3] == 2 &&
                        m.sent[2][4] == 50,
                    "GIF first frame header");
            require(m.sent[588][2] == 1, "GIF second frame index");
            Mock invalid;
            invalid.replies.push_back(pack(Block{0xF7, 1}));
            rejects([&] {
                uploadTft(invalid, frames, 0, 50);
            });
            require(invalid.sent.size() == 1, "TFT invalid ack stops before data");
            Mock echo;
            echo.replies.push_back(pack(buildTftImagePackets(image, 1).prepare));
            rejects([&] {
                uploadTft(echo, {image}, 1, 0);
            });
            require(echo.sent.size() == 1, "TFT echo rejected");
            Mock direct;
            direct.connection = Mode::Cable;
            rejects([&] {
                uploadTft(direct, {image}, 0, 0);
            });
            require(direct.sent.empty(), "TFT cable no write");
        }
        {
            MacroDraft d{3,
                         {{4, true, 127}, {4, false, 128}, {0xF0, true, 0}, {0xF0, false, 65535}}};
            const auto raw = encodeMacro(d);
            require(raw[0] == 3 && raw[2] == 4 && raw[3] == 255 && raw[4] == 4 && raw[5] == 0 &&
                        raw[6] == 128,
                    "Macro compact and extended delays");
            require(decodeMacro(raw) == d, "Macro round trip");
            auto pages = macroWritePackets(19, raw);
            require(pages.size() == 1 && pages[0][0] == 0x16 && pages[0][1] == 19 &&
                        pages[0][4] == 1,
                    "Macro write header");
            require(macroReadPacket(19, 3)[0] == 0x96, "Macro read header");
            rejects([&] {
                macroReadPacket(20, 0);
            });
            rejects([&] {
                macroReadPacket(0, 4);
            });
            rejects([&] {
                macroWritePackets(0, MacroBytes{});
            });
            auto bad = raw;
            bad[2] = 0xF9;
            rejects([&] {
                decodeMacro(bad);
            });
            MacroDraft large{1, std::vector<MacroEvent>(126, MacroEvent{4, true, 200})};
            rejects([&] {
                encodeMacro(large);
            });
            require(countdownPacket(90)[0] == 0x55 && countdownPacket(90)[8] == 90 &&
                        countdownPacket(1)[7] == 0xAA,
                    "Countdown bytes and checksum");
            rejects([&] {
                countdownPacket(0);
            });
            rejects([&] {
                countdownPacket(91);
            });
            Mock ble;
            ble.connection = Mode::Bluetooth;
            Protocol p(ble);
            rejects([&] {
                p.setCountdown(30);
            });
            require(ble.sent.empty(), "Countdown BLE remains blocked");
            const auto bleReply = [&](const MacroBytes& bytes) {
                for (unsigned i = 0; i < 4; ++i) {
                    Block b{};
                    std::copy_n(bytes.begin() + i * 64, 64, b.begin());
                    BtReport wrapped{};
                    wrapped[0] = 6;
                    wrapped[1] = 0x55;
                    std::copy(b.begin(), b.end(), wrapped.begin() + 2);
                    auto decoded = unpackBluetoothReply(wrapped, 0x96);
                    require(decoded.has_value() && *decoded == pack(b), "BLE raw macro response");
                    ble.replies.push_back(*decoded);
                }
            };
            MacroBytes initial{};
            bleReply(initial);
            bleReply(initial);
            bleReply(raw);
            bleReply(raw);
            MacroBytes bleVerified{};
            require(p.applyMacro(0, initial, raw, &bleVerified) && bleVerified == raw,
                    "BLE macro read-write double verification simulated");
            require(ble.sent.size() == 17 && ble.sent[8][1] == 0x16,
                    "BLE writes only after two matching reads");
            const auto req = packBluetooth(pack(macroReadPacket(0, 0)));
            require(req[0] == 6 && req[1] == 0x55 && req[2] == 0x96, "BLE macro envelope");
            BtReport raw77{};
            raw77[0] = 6;
            raw77[1] = 0x55;
            raw77[2] = 0x77;
            require(unpackBluetoothReply(raw77, 0x96) == pack(Block{0x77}),
                    "BLE raw macro byte 77 not a status report");
            require(!unpackBluetoothReply(packBluetooth(pack(Block{0x77, 80})), 0x96),
                    "BLE status does not match raw macro request");
            require(!unpackBluetoothReply(packBluetooth(pack(Block{0xD4})), 0xD3),
                    "BLE config filter preserved");
            Mock mismatch;
            mismatch.connection = Mode::Bluetooth;
            Protocol mp(mismatch);
            for (unsigned i = 0; i < 4; ++i) {
                Block b{};
                std::copy_n(raw.begin() + i * 64, 64, b.begin());
                mismatch.replies.push_back(pack(b));
            }
            rejects([&] {
                mp.applyMacro(0, initial, raw);
            });
            require(mismatch.sent.size() == 4 &&
                        std::all_of(mismatch.sent.begin(), mismatch.sent.end(),
                                    [](const Report& b) {
                                        return b[1] == 0x96;
                                    }),
                    "No BLE writes on changed snapshot");
            Mock cable;
            cable.connection = Mode::Cable;
            Protocol q(cable);
            const auto reply = [&](const MacroBytes& bytes) {
                for (unsigned i = 0; i < 4; ++i) {
                    Block b{};
                    std::copy_n(bytes.begin() + i * 64, 64, b.begin());
                    cable.replies.push_back(pack(b));
                }
            };
            MacroBytes old{};
            reply(old);
            reply(old);
            reply(raw);
            reply(raw);
            MacroBytes verified{};
            require(q.applyMacro(0, old, raw, &verified), "Macro write and readback simulated");
            require(verified == raw, "Macro verified snapshot returned without extra reads");
            require(cable.sent.size() == 17 && cable.sent[8][1] == 0x16,
                    "Macro write after two snapshots");
            for (const ButtonAction a :
                 {ButtonAction{3, 0, 0x83, 1}, ButtonAction{3, 0, 0x6F, 0},
                  ButtonAction{3, 0, 0x70, 0}, ButtonAction{0, 0, 0xE3, 0x2D},
                  ButtonAction{0, 0, 0xE3, 0x2E}, ButtonAction{6, 0x80, 0, 0},
                  ButtonAction{8, 0, 1, 0}, ButtonAction{8, 0, 2, 0}, ButtonAction{8, 0, 3, 0}})
                require(validButtonAction(a), "additional official action");
            require(!validButtonAction({8, 0, 4, 0}) && !validButtonAction({6, 0x81, 0, 0}),
                    "reject adjacent unknown actions");
            require(validButtonAction({9, 2, 19, 0}) && !validButtonAction({9, 0, 20, 0}) &&
                        validButtonAction({10, 24, 0, 0}) && validButtonAction({3, 0, 0x92, 1}),
                    "New official button actions");
        }

        Mock a;
        a.read(original);
        Protocol p(a);
        require(!p.setRate(1000), "no write on same rate");
        require(a.sent.size() == 6 && a.sent[0][1] == 0xF7 && a.sent[1][1] == 0xF6 &&
                    a.sent[1][2] == 5 && a.sent[2][1] == 0xFE && a.sent[2][2] == 0x40 &&
                    a.sent[3][1] == 0xD3 && a.sent[3][8] == 0x2C && a.sent[4][1] == 0xF7 &&
                    a.sent[5][1] == 0xFC,
                "read sequence");
        Mock b;
        b.read(original);
        b.ready(false);
        auto changed = original;
        changed[9] = 0x81;
        b.read(changed);
        Protocol q(b);
        require(q.setRate(8000), "verified write");
        require(std::count_if(b.sent.begin(), b.sent.end(),
                              [](const Report& r) {
                                  return r[1] == 0x53;
                              }) == 1,
                "single write");
        require(b.sent[9] == pack(buildWrite(original, 8000)), "exact write");
        Mock d;
        d.read(original);
        d.ready(false);
        changed[10] ^= 1;
        d.read(changed);
        Protocol r(d);
        rejects([&] {
            r.setRate(8000);
        });
        require(std::count_if(d.sent.begin(), d.sent.end(),
                              [](const Report& x) {
                                  return x[1] == 0x53;
                              }) == 1,
                "no stale restore");
        Mock e;
        e.read(bad);
        Protocol z(e);
        rejects([&] {
            z.setRate(8000);
        });
        require(std::none_of(e.sent.begin(), e.sent.end(),
                             [](const Report& x) {
                                 return x[1] == 0x53;
                             }),
                "reject unknown before write");
        Mock f;
        f.read(original);
        f.ready(false);
        for (int i = 0; i < 3; ++i)
            f.read(original);
        Protocol t(f);
        rejects([&] {
            t.setRate(8000);
        });
        require(std::count_if(f.sent.begin(), f.sent.end(),
                              [](const Report& x) {
                                  return x[1] == 0x53;
                              }) == 1,
                "read retries only");
        Mock g;
        for (int i = 0; i < 5; ++i)
            g.replies.push_back(Report{});
        Protocol unavailable(g);
        rejects([&] {
            unavailable.readRate();
        });
        require(g.sent.size() == 5, "bounded readiness");
        for (auto probe : {Probe::Dpi, Probe::Buttons, Probe::Profile}) {
            unsigned profile = probe == Probe::Profile ? 0 : 2;
            auto request = probeRequest(probe, profile);
            unsigned sum = 0;
            for (unsigned i = 0; i < 8; ++i)
                sum += request[i];
            require((sum & 255) == 255, "probe header checksum");
            Block reply{};
            reply[0] = static_cast<std::uint8_t>(probe);
            Mock m;
            m.read(reply);
            Protocol inspector(m);
            require(inspector.readProbe(probe, profile) == reply, "probe response");
            require(m.sent.size() == 6 && m.sent[3] == pack(request), "probe exact request");
        }
        Mock invalid;
        Protocol ip(invalid);
        rejects([&] {
            ip.readProbe(static_cast<Probe>(0x54));
        });
        rejects([&] {
            ip.readProbe(Probe::Dpi, 8);
        });
        require(invalid.sent.empty(), "reject unapproved probe before I/O");
        Block status{};
        status[2] = 62;
        status[5] = 1;
        status[6] = 2;
        require(batteryAvailable(status), "observed F7");
        status[2] = 101;
        require(!batteryAvailable(status), "invalid battery");
        status[2] = 61;
        status[5] = 0;
        require(!batteryAvailable(status), "unavailable mouse");
        status[5] = 1;
        require(batteryPercent(Mode::Receiver, status) == 61, "receiver battery percent");
        status[2] = 0;
        require(batteryPercent(Mode::Receiver, status) == 0, "receiver zero battery valid");
        status[0] = 1;
        require(!batteryPercent(Mode::Receiver, status), "receiver reading state not battery");
        require(!batteryPercent(Mode::Cable, status), "USB battery hidden");
        require(batteryPercent(Mode::Bluetooth, Block{0x77, 97}) == 97, "BLE battery percent");
        require(batteryPercent(Mode::Bluetooth, Block{0x77, 0}) == 0, "BLE zero battery valid");
        require(!batteryPercent(Mode::Bluetooth, Block{0x88, 97}), "BLE sleep no battery");
        require(!batteryPercent(Mode::Bluetooth, Block{0x77, 101}), "BLE invalid percent");
        Block dpi{};
        dpi[8] = 0xC2;
        dpi[9] = 1;
        require(readLe16(dpi, 8) == 450, "DPI little endian");
        rejects([&] {
            readLe16(dpi, 63);
        });
        Block d0{0x01, 0x00, 0xF0, 0x00, 0x01, 0x00, 0xF1, 0x00, 0x01, 0x00, 0xF2, 0x00,
                 0x00, 0xE0, 0xE1, 0x29, 0x01, 0x00, 0xF3, 0x00, 0x14, 0x00, 0x00, 0x00};
        require(describeButtons(d0).find(L"Ctrl izq. + Shift izq. + Esc") != std::wstring::npos,
                "D0 keyboard combination");
        auto rapid = d0;
        rapid[12] = 0x0B;
        rapid[13] = 4;
        rapid[14] = 100;
        rapid[15] = 10;
        require(describeButtons(rapid).find(L"Rapid-fire: A, intervalo 100 ms, repeticiones 10") !=
                    std::wstring::npos,
                "rapid fire mapping");
        rapid[14] = 255;
        rapid[15] = 255;
        require(describeButtons(rapid).find(L"255 ms, repeticiones 255") != std::wstring::npos,
                "rapid fire limits");
        auto mixed = d0;
        const std::uint8_t f7[] = {0, 0, 0x4E, 1, 0, 1, 2, 0, 0};
        std::copy(std::begin(f7), std::end(f7), mixed.begin());
        require(batteryAvailable(mixed), "mixed F7 signature");
        rejects([&] {
            describeButtons(mixed);
        });
        Mock recover;
        recover.read(mixed);
        recover.read(d0);
        recover.read(d0);
        Protocol rp(recover);
        auto ok = rp.readStableButtons(7);
        require(ok.consistent && ok.attempts == 3 && ok.block == d0, "recover D0 after F7");
        require(std::count_if(recover.sent.begin(), recover.sent.end(),
                              [](const Report& x) {
                                  return x[1] == 0xD0 && x[2] == 7;
                              }) == 3,
                "correct profile in all retries");
        Mock unstable;
        unstable.read(d0);
        unstable.read(rapid);
        unstable.read(d0);
        unstable.read(rapid);
        Protocol up(unstable);
        auto no = up.readStableButtons(0);
        require(!no.consistent && no.attempts == 4, "bounded D0 mismatch");
        Mock contaminated;
        for (int i = 0; i < 4; ++i)
            contaminated.read(mixed);
        Protocol cp(contaminated);
        require(!cp.readStableButtons(0).consistent, "reject repeated F7");
        Mock echo;
        for (int i = 0; i < 4; ++i)
            echo.read(probeRequest(Probe::Buttons, 0));
        Protocol ep(echo);
        require(!ep.readStableButtons(0).consistent, "reject repeated D0 request echo");
        Block d4{0xD4, 7, 1,    6,    0, 0, 0, 0x24, 0x90, 1, 0x20, 3, 0xB0, 4, 0x40, 6,
                 0x60, 9, 0x80, 0x0C, 0, 0, 0, 0,    0x90, 1, 0x20, 3, 0xB0, 4, 0x40, 6,
                 0x60, 9, 0x80, 0x0C, 0, 0, 0, 0,    0xFF, 0, 0};
        auto text = describeDpi(d4, 7);
        require(text.find(L"Nivel 1: 400 DPI | #FF0000") != std::wstring::npos, "DPI RGB");
        require(text.find(L"Nivel 2: 800 DPI") != std::wstring::npos &&
                    text.find(L"Niveles no nulos: 6") != std::wstring::npos,
                "DPI decode");
        d4[3] = 8;
        require(describeDpi(d4, 7).find(L"Niveles no nulos: 6") != std::wstring::npos,
                "raw count not enabled count");
        rejects([&] {
            describeDpi(d4, 0);
        });
        d4[2] = 8;
        rejects([&] {
            describeDpi(d4, 7);
        });
        Block d3{};
        d3[0] = 0xD3;
        d3[8] = 7;
        d3[9] = 0x84;
        d3[10] = 8;
        d3[12] = 4;
        d3[0x28] = 120;
        d3[0x2C] = 60;
        d3[0x34] = 2;
        d3[0x35] = 1;
        auto desc = describeD3(d3);
        require(desc.find(L"Perfil activo: 8") != std::wstring::npos &&
                    desc.find(L"Suspensión Bluetooth: 120 s") != std::wstring::npos &&
                    desc.find(L"LOD: 2 mm") != std::wstring::npos,
                "D3 verified fields");
        Block profile{0x85, 7};
        require(describeProfile(profile).find(L"8 de 8") != std::wstring::npos, "profile 8");
        profile[1] = 8;
        rejects([&] {
            describeProfile(profile);
        });
        auto bt = packBluetooth(pack(Block{0xD3, 0, 0, 0, 0, 0, 0, 0x2C}));
        require(bt.size() == 66 && bt[0] == 6 && bt[1] == 0x55 && bt[2] == 0xD3 && bt[9] == 0x2C,
                "Bluetooth envelope");
        bt = packBluetooth(pack(Block{0x77}));
        require(bt[0] == 6 && bt[1] == 0x77 && bt[2] == 0, "Bluetooth status envelope");
        Block base{0xD3, 0, 0, 0, 0, 0, 0, 0x2C, 0, 1, 6};
        auto deb = buildD3Write(base, 10, 5);
        require(deb[0] == 0x53 && deb[7] == 0xAC && deb[10] == 5 && deb[9] == 1, "debounce packet");
        auto prof = buildD3Write(base, 8, 7);
        require(prof[8] == 7 && prof[7] == 0xAC, "profile packet");
        auto button = buildButtonWrite(1, 3, {3, 0, 0xE2, 0});
        require(button[0] == 0x50 && button[1] == 1 && button[2] == 3 && button[7] == 0xAB &&
                    button[8] == 3 && button[10] == 0xE2,
                "captured button packet");
        require(buildButtonWrite(1, 0, {3, 0, 0xE2, 0})[2] == 0, "physical left address");
        d4[2] = 1;
        auto dp = buildDpiWrite(d4, 7, 0, 600);
        require(dp[0] == 0x54 && readLe16(dp, 8) == 600 && readLe16(dp, 24) == 600, "DPI packet");
        for (unsigned i = 8; i < 64; ++i)
            if (i != 8 && i != 9 && i != 24 && i != 25)
                require(dp[i] == d4[i], "DPI preserve");
        for (auto mode : {Mode::Cable, Mode::Bluetooth}) {
            Mock direct;
            direct.connection = mode;
            direct.replies.push_back(pack(base));
            auto after = base;
            after[10] = 5;
            direct.replies.push_back(pack(after));
            Protocol directP(direct);
            require(directP.setDebounce(5), "direct write");
            require(direct.sent.size() == 3 && direct.sent[0][1] == 0xD3 &&
                        direct.sent[1] == pack(deb) && direct.sent[2][1] == 0xD3,
                    "direct sequence without FC/F7");
            rejects([&] {
                directP.setRate(8000);
            });
            require(direct.sent.size() == 3, "limit before I/O");
        }
        // v0.1.4: new editor operations, preserving every unrelated byte.
        auto settings = base;
        settings[12] = 0xA1;
        settings[0x2A] = 0xB4;
        settings[0x2E] = 0xC5;
        const auto checkSetting = [&](Setting field, unsigned value, unsigned offset,
                                      unsigned count = 1) {
            auto cmd = buildSettingWrite(settings, field, value);
            require(cmd[0] == 0x53 && cmd[7] == 0xAC, "setting header");
            auto read = cmd;
            read[0] = 0xD3;
            require(settingValue(read, field) == value, "setting round trip");
            for (unsigned j = 8; j < 64; ++j)
                if (j < offset || j >= offset + count)
                    require(cmd[j] == settings[j], "setting preserves other bytes");
            return cmd;
        };
        checkSetting(Setting::Debounce, 8, 10);
        checkSetting(Setting::Profile, 7, 8);
        checkSetting(Setting::Scroll, 255, 15);
        auto ripple = checkSetting(Setting::Ripple, 1, 12);
        require(ripple[12] == 0xA5, "Ripple bit mask");
        ripple[0] = 0xD3;
        require(buildSettingWrite(ripple, Setting::Ripple, 0)[12] == 0xA1,
                "Ripple clears only its bit");
        checkSetting(Setting::DoubleClick, 255, 14);
        checkSetting(Setting::ButtonToWheel, 1, 16);
        rejects([&] {
            buildSettingWrite(settings, Setting::DoubleClick, 0);
        });
        rejects([&] {
            buildSettingWrite(settings, Setting::ButtonToWheel, 256);
        });
        checkSetting(Setting::Lod, 2, 0x34);
        checkSetting(Setting::Straight, 1, 0x35);
        checkSetting(Setting::SleepBluetooth, 120, 0x28, 2);
        checkSetting(Setting::SleepReceiver, 60, 0x2C, 2);
        rejects([&] {
            buildSettingWrite(settings, Setting::Scroll, 0);
        });
        rejects([&] {
            buildSettingWrite(settings, Setting::Ripple, 2);
        });
        rejects([&] {
            buildSettingWrite(settings, Setting::Lod, 3);
        });
        rejects([&] {
            buildSettingWrite(settings, Setting::SleepReceiver, 3601);
        });
        checkSetting(Setting::SleepReceiver, 120, 0x2C, 2);
        checkSetting(Setting::SleepBluetooth, 3600, 0x28, 2);
        checkSetting(Setting::SleepReceiver, 3600, 0x2C, 2);
        rejects([&] {
            buildSettingWrite(settings, Setting::SleepReceiver, 21);
        });
        auto levels = d4;
        levels[3] = 8;
        auto level = buildLevelWrite(levels, 7, 6, 750, 0x123456, true);
        require(level[0] == 0x54 && level[2] == 6 && level[3] == 8 && readLe16(level, 20) == 750 &&
                    readLe16(level, 36) == 750 && level[58] == 0x12 && level[59] == 0x34 &&
                    level[60] == 0x56,
                "enable, color and select DPI");
        for (unsigned j = 8; j < 64; ++j)
            if (j != 20 && j != 21 && j != 36 && j != 37 && (j < 58 || j > 60))
                require(level[j] == levels[j], "level preserves other bytes");
        auto extremes = buildLevelWriteXY(levels, 7, 0, 50, 42000, 0x123456, false);
        require(readLe16(extremes, 8) == 50 && readLe16(extremes, 24) == 42000,
                "official DPI bounds");
        rejects([&] {
            buildLevelWriteXY(levels, 7, 0, 49, 42000, 0, false);
        });
        rejects([&] {
            buildLevelWriteXY(levels, 7, 0, 50, 42050, 0, false);
        });
        auto xy = buildLevelWriteXY(levels, 7, 0, 800, 1200, 0x123456, false);
        require(readLe16(xy, 8) == 800 && readLe16(xy, 24) == 1200, "independent axes");
        rejects([&] {
            buildLevelWriteXY(levels, 7, 0, 800, 0, 0, false);
        });
        {
            Mock m;
            m.connection = Mode::Cable;
            Block id{0x8F, 0x3B, 0x07};
            m.replies.push_back(pack(id));
            Protocol p(m);
            require(p.identity() == id && m.sent[0] == pack(Block{0x8F, 0, 0, 0, 0, 0, 0, 0x70}),
                    "identity read");
            m.replies.push_back(m.sent[0]);
            rejects([&] {
                p.identity();
            });
        }
        auto disabled = buildLevelWrite(levels, 7, 0, 0, 0xFF0000, false);
        require(readLe16(disabled, 8) == 0 && readLe16(disabled, 24) == 0, "disable level");
        rejects([&] {
            buildLevelWrite(levels, 7, 1, 0, 0, false);
        });
        rejects([&] {
            buildLevelWrite(levels, 7, 6, 0, 0, true);
        });
        rejects([&] {
            buildLevelWrite(levels, 7, 6, 777, 0, false);
        });
        // v0.1.9: expand the known six-slot header when enabling slot 7 or 8.
        auto limited = levels;
        limited[3] = 6;
        const auto expanded = buildLevelWrite(limited, 7, 6, 5600, 0xFF00FF, false);
        auto expectedDpi = limited;
        expectedDpi[0] = 0x54;
        expectedDpi[3] = 8;
        expectedDpi[7] = 0x9B;
        expectedDpi[20] = expectedDpi[36] = 0xE0;
        expectedDpi[21] = expectedDpi[37] = 0x15;
        expectedDpi[58] = 0xFF;
        expectedDpi[59] = 0;
        expectedDpi[60] = 0xFF;
        require(expanded == expectedDpi, "expand 06 to 08; exact packet and preserved bytes");
        auto expandedRead = expanded;
        expandedRead[0] = 0xD4;
        expandedRead[7] = 0x1B;
        const auto eighth = buildLevelWriteXY(expandedRead, 7, 7, 6400, 12800, 0xFFFFFF, true);
        require(eighth[3] == 8 && eighth[2] == 7 && readLe16(eighth, 22) == 6400 &&
                    readLe16(eighth, 38) == 12800,
                "enable eighth independent axes");
        const auto directEighth = buildLevelWrite(limited, 7, 7, 6400, 0xFFFFFF, false);
        require(directEighth[3] == 8 && readLe16(directEighth, 20) == 0 &&
                    readLe16(directEighth, 22) == 6400,
                "eighth can be enabled independently");
        auto eighthRead = eighth;
        eighthRead[0] = 0xD4;
        rejects([&] {
            buildLevelWriteXY(eighthRead, 7, 7, 0, 0, 0xFFFFFF, false);
        });
        const auto chooseFirst = buildLevelWriteXY(eighthRead, 7, 0, 400, 400, 0xFF0000, true);
        auto firstRead = chooseFirst;
        firstRead[0] = 0xD4;
        const auto off8 = buildLevelWriteXY(firstRead, 7, 7, 0, 0, 0xFFFFFF, false);
        require(off8[3] == 8 && off8[2] == 0 && readLe16(off8, 22) == 0 && readLe16(off8, 38) == 0,
                "disable eighth without shrinking header");
        auto unknown = limited;
        unknown[3] = 5;
        rejects([&] {
            buildLevelWrite(unknown, 7, 6, 5600, 0, false);
        });
        unknown[3] = 9;
        rejects([&] {
            buildLevelWrite(unknown, 7, 6, 5600, 0, false);
        });
        auto last = limited;
        for (unsigned i = 1; i < 8; ++i) {
            last[8 + 2 * i] = last[9 + 2 * i] = last[24 + 2 * i] = last[25 + 2 * i] = 0;
        }
        last[2] = 0;
        rejects([&] {
            buildLevelWrite(last, 7, 0, 0, 0, false);
        });
        // The same expansion must be transmitted once and verified for each transport.
        for (auto mode : {Mode::Receiver, Mode::Cable, Mode::Bluetooth}) {
            Mock m;
            m.connection = mode;
            auto reply = [&](const Block& b) {
                if (mode == Mode::Receiver)
                    m.read(b);
                else
                    m.replies.push_back(pack(b));
            };
            auto profileD3 = base;
            profileD3[8] = 7;
            reply(profileD3);
            reply(limited);
            reply(profileD3);
            if (mode == Mode::Receiver)
                m.ready(false);
            reply(expandedRead);
            reply(profileD3);
            Protocol pr(m);
            Block verified{};
            require(pr.applyLevelXY(limited, 6, 5600, 5600, 0xFF00FF, false, &verified),
                    "verified DPI expansion");
            require(verified == expandedRead, "DPI table refresh uses verified snapshot");
            require(std::count(m.sent.begin(), m.sent.end(), pack(expanded)) == 1 &&
                        m.replies.empty(),
                    "one expansion write and complete readback");
            reply(profileD3);
            reply(expandedRead);
            verified = {};
            require(!pr.applyLevelXY(expandedRead, 6, 5600, 5600, 0xFF00FF, false, &verified),
                    "no redundant expansion write");
            require(verified == expandedRead, "DPI no-op returns actual snapshot");
            require(std::count(m.sent.begin(), m.sent.end(), pack(expanded)) == 1,
                    "unchanged DPI not written");
        }
        // Batch editor: switch active level, disable previous, edit other rows and RGB.
        auto table = readDpiTable(limited);
        table[1].x = table[1].y = 0; // old active
        table[0].x = 900;
        table[0].y = 1200;
        table[6] = {5600, 6400, 0x123456};
        table[7] = {12800, 12800, 0xABCDEF};
        const auto tableCommand = buildDpiTableWrite(limited, 7, table, 6);
        auto tableRead = tableCommand;
        tableRead[0] = 0xD4;
        tableRead[7] = static_cast<std::uint8_t>(tableRead[7] - 0x80);
        require(tableCommand[0] == 0x54 && tableCommand[2] == 6 && tableCommand[3] == 8 &&
                    tableCommand[7] == 0x96,
                "batch header and checksum");
        require(readLe16(tableRead, 10) == 0 && readLe16(tableRead, 26) == 0 &&
                    readLe16(tableRead, 8) == 900 && readLe16(tableRead, 24) == 1200,
                "disable old active and edit other row");
        require(readLe16(tableRead, 20) == 5600 && readLe16(tableRead, 36) == 6400 &&
                    readLe16(tableRead, 22) == 12800 && tableRead[58] == 0x12 &&
                    tableRead[59] == 0x34 && tableRead[60] == 0x56,
                "enable both extra levels and RGB");
        for (unsigned i = 2; i < 6; ++i) {
            require(readLe16(tableRead, 8 + 2 * i) == readLe16(limited, 8 + 2 * i) &&
                        readLe16(tableRead, 24 + 2 * i) == readLe16(limited, 24 + 2 * i),
                    "batch preserves unrelated axes");
        }
        for (unsigned i = 4; i < 7; ++i)
            require(tableRead[i] == limited[i], "batch preserves unknown header");
        rejects([&] {
            buildDpiTableWrite(limited, 7, table, 1);
        });
        rejects([&] {
            buildDpiTableWrite(limited, 7, table, 8);
        });
        auto badTable = table;
        badTable[0].y = 0;
        rejects([&] {
            buildDpiTableWrite(limited, 7, badTable, 6);
        });
        badTable = table;
        badTable[0].x = 777;
        rejects([&] {
            buildDpiTableWrite(limited, 7, badTable, 6);
        });
        badTable = table;
        badTable[0].rgb = 0x1000000;
        rejects([&] {
            buildDpiTableWrite(limited, 7, badTable, 6);
        });
        badTable = {};
        rejects([&] {
            buildDpiTableWrite(limited, 7, badTable, 0);
        });
        for (auto mode : {Mode::Receiver, Mode::Cable, Mode::Bluetooth}) {
            Mock m;
            m.connection = mode;
            Protocol pr(m);
            const auto reply = [&](const Block& b) {
                if (mode == Mode::Receiver)
                    m.read(b);
                else
                    m.replies.push_back(pack(b));
            };
            auto config = base;
            config[8] = 7;
            rejects([&] {
                pr.applyDpiTable(limited, table, 1);
            });
            require(m.sent.empty(), "invalid batch rejected before I/O");
            reply(config);
            reply(limited);
            reply(config);
            if (mode == Mode::Receiver)
                m.ready(false);
            reply(tableRead);
            reply(config);
            Block verified{};
            require(pr.applyDpiTable(limited, table, 6, &verified) && verified == tableRead,
                    "batch verified on each transport");
            require(std::count(m.sent.begin(), m.sent.end(), pack(tableCommand)) == 1 &&
                        m.replies.empty(),
                    "exactly one batch write");
            reply(config);
            reply(tableRead);
            require(!pr.applyDpiTable(tableRead, table, 6, &verified) && verified == tableRead,
                    "unchanged table omitted");
            reply(config);
            reply(tableRead);
            rejects([&] {
                pr.applyDpiTable(limited, table, 6);
            });
            require(std::count(m.sent.begin(), m.sent.end(), pack(tableCommand)) == 1 &&
                        m.replies.empty(),
                    "no write for stale or unchanged table");
            // A mismatch after the write is an error, never an automatic retry.
            Mock mismatch;
            mismatch.connection = mode;
            Protocol mp(mismatch);
            const auto add = [&](const Block& b) {
                if (mode == Mode::Receiver)
                    mismatch.read(b);
                else
                    mismatch.replies.push_back(pack(b));
            };
            add(config);
            add(limited);
            add(config);
            if (mode == Mode::Receiver)
                mismatch.ready(false);
            add(limited);
            rejects([&] {
                mp.applyDpiTable(limited, table, 6);
            });
            require(std::count(mismatch.sent.begin(), mismatch.sent.end(), pack(tableCommand)) == 1,
                    "mismatched readback not retried");
        }
        auto distinct = levels;
        distinct[24] ^= 1;
        rejects([&] {
            buildLevelWrite(distinct, 7, 0, 750, 0, false);
        });
        require(validButtonAction({0, 0xE0, 0xE1, 0x29}) &&
                    validButtonAction({0x0B, 4, 255, 255}) && validButtonAction({0, 0, 0, 0}),
                "known button formats");
        require(!validButtonAction({0, 4, 0, 5}) && !validButtonAction({0, 4, 4, 0}) &&
                    !validButtonAction({0x0B, 4, 0, 5}) && !validButtonAction({0xFF, 0, 0, 0}),
                "reject unknown button formats");
        for (unsigned slot = 1; slot <= 4; ++slot) {
            auto c = buildButtonWrite(7, slot, {3, 0, 0xE9, 0});
            require(c[1] == 7 && c[2] == slot && c[10] == 0xE9, "button address");
        }
        require(ApexButtonSlots == std::array<unsigned, 7>{0, 1, 2, 3, 4, 14, 15},
                "physical button mapping");
        for (unsigned slot = 0; slot <= 16; ++slot) {
            if (writableButtonSlot(slot)) {
                auto c = buildButtonWrite(7, slot, {3, 0, 0xE9, 0});
                require(c[0] == 0x50 && c[1] == 7 && c[2] == slot &&
                            c[7] == 255 - 0x50 - 7 - slot && c[10] == 0xE9,
                        "exact physical button address");
            } else
                rejects([&] {
                    buildButtonWrite(7, slot, {0, 0, 0, 0});
                });
        }
        require(validButtonAction({1, 0, 0xF5, 1}) && validButtonAction({1, 0, 0xF5, 255}),
                "factory wheel actions");
        require(!validButtonAction({1, 0, 0xF5, 0}) && !validButtonAction({1, 0, 0xF5, 2}) &&
                    !validButtonAction({1, 0, 0xF9, 1}),
                "reject unsupported wheel actions");
        // Dynamic left-click protection, including the CLI shortcut path.
        const ButtonAction leftClick{1, 0, 0xF0, 0}, shortcut{0, 0xE3, 0xE1, 8};
        for (unsigned slot : {14u, 15u}) {
            rejects([&] {
                buildButtonWrite(0, slot, {9, 2, 0, 0});
            });
            require(buildButtonWrite(0, slot, {9, 1, 0, 0})[2] == slot,
                    "wheel toggle macro allowed");
        }
        for (auto mode : {Mode::Receiver, Mode::Cable, Mode::Bluetooth}) {
            Mock m;
            m.connection = mode;
            Protocol p(m);
            auto reply = [&](const Block& b) {
                if (mode == Mode::Receiver)
                    m.read(b);
                else
                    m.replies.push_back(pack(b));
            };
            auto config = base;
            config[8] = 7;
            auto before = d0;
            auto moved = before;
            std::copy(leftClick.begin(), leftClick.end(), moved.begin() + 12);
            auto reassigned = moved;
            std::copy(shortcut.begin(), shortcut.end(), reassigned.begin());
            auto wheelOnly = reassigned;
            std::copy(shortcut.begin(), shortcut.end(), wheelOnly.begin() + 12);
            std::copy(leftClick.begin(), leftClick.end(), wheelOnly.begin() + 56);
            require(hasUsableLeftClick(before) && hasUsableLeftClick(reassigned) &&
                        !hasUsableLeftClick(wheelOnly),
                    "usable left click must be a press button");
            auto readBefore = [&](const Block& b) {
                reply(config);
                reply(b);
                reply(b);
            };
            auto finish = [&](const Block& b) {
                reply(config);
                if (mode == Mode::Receiver)
                    m.ready(false);
                reply(b);
                reply(b);
                reply(config);
            };
            readBefore(before);
            rejects([&] {
                p.applyButton(7, before, 0, shortcut);
            });
            readBefore(before);
            finish(moved);
            require(p.applyButton(7, before, 3, leftClick), "assign alternate left first");
            readBefore(moved);
            finish(reassigned);
            require(p.applyButton(7, moved, 0, shortcut), "reassign physical left");
            readBefore(reassigned);
            rejects([&] {
                p.applyButton(7, reassigned, 3, shortcut);
            });
            readBefore(reassigned);
            rejects([&] {
                p.setForward(true);
            });
            readBefore(reassigned);
            auto restored = reassigned;
            std::copy(leftClick.begin(), leftClick.end(), restored.begin());
            finish(restored);
            require(p.applyButton(7, reassigned, 0, leftClick), "restore physical left");
            require(m.replies.empty() && std::count_if(m.sent.begin(), m.sent.end(),
                                                       [](const Report& r) {
                                                           return r[1] == 0x50;
                                                       }) == 3,
                    "guard never writes last left; restores normally");
        }
        for (auto mode : {Mode::Receiver, Mode::Cable, Mode::Bluetooth})
            for (unsigned slot : {14u, 15u}) {
                Mock m;
                m.connection = mode;
                Protocol p(m);
                auto reply = [&](const Block& b) {
                    if (mode == Mode::Receiver)
                        m.read(b);
                    else
                        m.replies.push_back(pack(b));
                };
                auto config = base;
                config[8] = 7;
                auto before = d0;
                before[56] = before[60] = 1;
                before[58] = before[62] = 0xF5;
                before[59] = 1;
                before[63] = 255;
                auto after = before;
                const ButtonAction action{3, 0, 0xE9, 0};
                std::copy(action.begin(), action.end(), after.begin() + 4 * slot);
                reply(config);
                reply(before);
                reply(before);
                reply(config);
                if (mode == Mode::Receiver)
                    m.ready(false);
                reply(after);
                reply(after);
                reply(config);
                require(p.applyButton(7, before, slot, action), "wheel reassignment verified");
                const ButtonAction original{1, 0, 0xF5,
                                            static_cast<std::uint8_t>(slot == 14 ? 1 : 255)};
                reply(config);
                reply(after);
                reply(after);
                reply(config);
                if (mode == Mode::Receiver)
                    m.ready(false);
                reply(before);
                reply(before);
                reply(config);
                require(p.applyButton(7, after, slot, original), "wheel restoration verified");
                reply(config);
                reply(before);
                reply(before);
                require(!p.applyButton(7, before, slot, original), "wheel no-op");
                reply(config);
                reply(before);
                reply(before);
                rejects([&] {
                    p.applyButton(7, after, slot, action);
                });
                require(m.replies.empty() && std::count_if(m.sent.begin(), m.sent.end(),
                                                           [](const Report& r) {
                                                               return r[1] == 0x50;
                                                           }) == 2,
                        "wheel no redundant or stale writes");
            }
        for (auto mode : {Mode::Receiver, Mode::Cable, Mode::Bluetooth}) {
            Mock m;
            m.connection = mode;
            auto reply = [&](const Block& b) {
                if (mode == Mode::Receiver)
                    m.read(b);
                else
                    m.replies.push_back(pack(b));
            };
            auto route = [&]() {
                if (mode == Mode::Receiver)
                    m.ready(false);
            };
            auto snapshot = settings;
            reply(snapshot);
            route();
            auto after = snapshot;
            after[12] |= 4;
            reply(after);
            Protocol pr(m);
            require(pr.applySetting(snapshot, Setting::Ripple, 1), "verified editor setting");
            reply(after);
            require(!pr.applySetting(after, Setting::Ripple, 1), "editor no-op");
            reply(after);
            rejects([&] {
                pr.applySetting(snapshot, Setting::Lod, 2);
            });
            require(std::count_if(m.sent.begin(), m.sent.end(),
                                  [](const Report& x) {
                                      return x[1] == 0x53;
                                  }) == 1,
                    "stale or noop never writes");
            auto profileD3 = base;
            profileD3[8] = 7;
            reply(profileD3);
            reply(levels);
            reply(profileD3);
            route();
            auto levelAfter = level;
            levelAfter[0] = 0xD4;
            reply(levelAfter);
            reply(profileD3);
            require(pr.applyLevel(levels, 6, 750, 0x123456, true), "verified editor DPI");
            reply(profileD3);
            reply(d0);
            reply(d0);
            reply(profileD3);
            route();
            auto buttonAfter = d0;
            buttonAfter[16] = 3;
            buttonAfter[17] = 0;
            buttonAfter[18] = 0xE9;
            buttonAfter[19] = 0;
            reply(buttonAfter);
            reply(buttonAfter);
            reply(profileD3);
            require(pr.applyButton(7, d0, 4, {3, 0, 0xE9, 0}), "verified editor button");
            require(m.replies.empty(), "simulation consumed expected responses");
        }
        // Native general editor: aggregate only changed fields in one verified D3 write.
        GeneralValues values{};
        for (std::size_t i = 0; i < GeneralFields.size(); ++i)
            values[i] = settingValue(settings, GeneralFields[i]);
        const auto unchangedValues = values;
        values[0] = 5;
        values[1] = 3;
        values[2] = 21;
        values[3] = 1;
        values[4] = 2;
        values[5] = 1;
        values[6] = 120;
        values[7] = 60;
        values[8] = 24;
        values[9] = 25;
        auto batch = buildGeneralWrite(settings, values);
        auto expectedBatch = settings;
        expectedBatch[0] = 0x53;
        expectedBatch[7] = 0xAC;
        expectedBatch[10] = 5;
        expectedBatch[8] = 3;
        expectedBatch[15] = 21;
        expectedBatch[12] |= 4;
        expectedBatch[0x34] = 2;
        expectedBatch[0x35] = 1;
        expectedBatch[0x28] = 120;
        expectedBatch[0x29] = 0;
        expectedBatch[0x2C] = 60;
        expectedBatch[0x2D] = 0;
        expectedBatch[14] = 24;
        expectedBatch[16] = 25;
        require(batch == expectedBatch, "batch preserves all unrelated bytes and rate");
        auto invalidValues = values;
        invalidValues[0] = 11;
        rejects([&] {
            buildGeneralWrite(settings, invalidValues);
        });
        invalidValues = values;
        invalidValues[6] = 42;
        rejects([&] {
            buildGeneralWrite(settings, invalidValues);
        });
        auto noChange = buildGeneralWrite(settings, unchangedValues);
        require(std::equal(noChange.begin() + 8, noChange.end(), settings.begin() + 8),
                "unknown unchanged values preserved");
        for (auto mode : {Mode::Receiver, Mode::Cable, Mode::Bluetooth}) {
            Mock m;
            m.connection = mode;
            auto reply = [&](const Block& b) {
                if (mode == Mode::Receiver)
                    m.read(b);
                else
                    m.replies.push_back(pack(b));
            };
            Protocol pr(m);
            Block verified{};
            auto after = batch;
            after[0] = 0xD3;
            after[7] = 0x2C;
            reply(settings);
            if (mode == Mode::Receiver)
                m.ready(false);
            reply(after);
            require(pr.applyGeneral(settings, values, &verified) && verified == after,
                    "verified batch D3");
            reply(after);
            require(!pr.applyGeneral(after, values, &verified) && verified == after,
                    "batch no-op snapshot");
            reply(after);
            rejects([&] {
                pr.applyGeneral(settings, values);
            });
            reply(after);
            rejects([&] {
                pr.applyGeneral(after, invalidValues);
            });
            require(std::count_if(m.sent.begin(), m.sent.end(),
                                  [](const Report& r) {
                                      return r[1] == 0x53;
                                  }) == 1 &&
                        m.replies.empty(),
                    "only one D3 write; stale or invalid data denied");
        }
        // CLI and GUI must use the same builder and confirm the selected profile.
        for (auto mode : {Mode::Receiver, Mode::Cable, Mode::Bluetooth}) {
            Mock cli;
            cli.connection = mode;
            auto reply = [&](const Block& b) {
                if (mode == Mode::Receiver)
                    cli.read(b);
                else
                    cli.replies.push_back(pack(b));
            };
            auto config = base;
            config[8] = 7;
            const auto current = d4;
            const auto command = buildDpiWrite(current, 7, 0, 600);
            const unsigned color =
                (unsigned(current[40]) << 16) | (unsigned(current[41]) << 8) | current[42];
            require(command == buildLevelWriteXY(current, 7, 0, 600, 600, color, false),
                    "shared DPI builder");
            reply(config);
            reply(current);
            reply(config);
            if (mode == Mode::Receiver)
                cli.ready(false);
            auto after = command;
            after[0] = 0xD4;
            reply(after);
            reply(config);
            Protocol pr(cli);
            require(pr.setDpi(0, 600), "CLI D4 write confirmed");
            require(std::count(cli.sent.begin(), cli.sent.end(), pack(command)) == 1,
                    "single CLI DPI write");
            reply(config);
            reply(after);
            require(!pr.setDpi(0, 600), "CLI DPI no-op");
            require(cli.replies.empty(), "CLI DPI no extra transfers on no-op");
        }
        Mock usb;
        usb.connection = Mode::Cable;
        auto high = base;
        high[9] = 0x81;
        usb.replies.push_back(pack(high));
        Protocol guard(usb);
        rejects([&] {
            guard.applySetting(high, Setting::Debounce, 7);
        });
        require(usb.sent.size() == 1 && usb.sent[0][1] == 0xD3, "USB guard prevents write");
        // GearHub USB captures: all four frequencies, exact bytes on the wire.
        const Block gearHubUsb{
            0x53, 0, 0, 0, 0, 0, 0,    0xAC, 0, 8, 2, 0, 0, 0, 0x0C, 1, 1, 0xFF, 8,    0, 0, 0,
            0,    0, 3, 3, 4, 7, 0xFF, 0,    0, 0, 0, 0, 0, 0, 0,    0, 0, 0,    0x14, 0, 5, 0,
            0x14, 0, 5, 0, 0, 0, 0x64, 0x64, 1, 0, 0, 0, 0, 0, 0,    0, 0, 0,    0,    0};
        auto gearHubBefore = gearHubUsb;
        gearHubBefore[0] = 0xD3;
        gearHubBefore[7] = 0x2C;
        for (unsigned i = 0; i < 4; ++i) {
            auto packet = gearHubUsb;
            packet[9] = Codes[i];
            require(buildWrite(gearHubBefore, Rates[i]) == packet,
                    "GearHub exact USB polling capture");
        }
        require(buildButtonWrite(0, 3, {1, 0, 0xF4, 0}) ==
                    Block{0x50, 0, 3, 0, 0, 0, 0, 0xAC, 1, 0, 0xF4, 0},
                "GearHub button 3 default capture");
        require(buildButtonWrite(0, 4, {1, 0, 0xF3, 0}) ==
                    Block{0x50, 0, 4, 0, 0, 0, 0, 0xAB, 1, 0, 0xF3, 0},
                "GearHub button 4 default capture");
        // Factory reset: official captured defaults, all three simulated transports.
        const Block factoryD3{0xD3, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2C, 0x00, 0x01, 0x02,
                              0x00, 0x00, 0x00, 0x0C, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
                              0x00, 0x00, 0x03, 0x03, 0x04, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0x01,
                              0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0x14, 0x00, 0x05, 0x00,
                              0x14, 0x00, 0x05, 0x00, 0x00, 0x00, 0x64, 0x64, 0x01, 0x00, 0x00,
                              0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        const Block factoryDpi{0xD4, 0x00, 0x01, 0x06, 0x00, 0x00, 0x00, 0x2B, 0x90, 0x01, 0x20,
                               0x03, 0xB0, 0x04, 0x40, 0x06, 0x60, 0x09, 0x80, 0x0C, 0x00, 0x00,
                               0x00, 0x00, 0x90, 0x01, 0x20, 0x03, 0xB0, 0x04, 0x40, 0x06, 0x60,
                               0x09, 0x80, 0x0C, 0x00, 0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00,
                               0xFF, 0x00, 0x00, 0x00, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00,
                               0xFF, 0x00, 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0xFF};
        const Block factoryD0{0x01, 0x00, 0xF0, 0x00, 0x01, 0x00, 0xF1, 0x00, 0x01, 0x00, 0xF2,
                              0x00, 0x01, 0x00, 0xF4, 0x00, 0x01, 0x00, 0xF3, 0x00, 0x14, 0x00,
                              0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                              0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                              0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0xF9, 0x01, 0x01, 0x00, 0xF9,
                              0xFF, 0x01, 0x00, 0xF5, 0x01, 0x01, 0x00, 0xF5, 0xFF};
        // Partial reset matches official DPI defaults and preserves custom colors,
        // the observed layout header and non-target D3 fields.
        auto customDpi = factoryDpi;
        customDpi[1] = 3;
        customDpi[2] = 6;
        customDpi[3] = 8;
        customDpi[20] = 0x20;
        customDpi[21] = 0x03;
        customDpi[36] = 0x20;
        customDpi[37] = 0x03;
        customDpi[40] = 0x42;
        customDpi[4] = 0x99;
        const auto dpiReset = buildDpiReset(customDpi);
        require(dpiReset[0] == 0x54 && dpiReset[1] == 3 && dpiReset[2] == 1 && dpiReset[3] == 8 &&
                    dpiReset[4] == 0x99,
                "DPI reset preserves profile/layout");
        require(std::equal(dpiReset.begin() + 8, dpiReset.begin() + 40, factoryDpi.begin() + 8) &&
                    std::equal(dpiReset.begin() + 40, dpiReset.end(), customDpi.begin() + 40),
                "DPI reset values only, preserve RGB");
        for (auto slot : ApexButtonSlots) {
            auto action = defaultButtonAction(slot);
            require(std::equal(action.begin(), action.end(), factoryD0.begin() + 4 * slot),
                    "default action for all seven controls");
        }
        rejects([&] {
            defaultButtonAction(5);
        });
        rejects([&] {
            defaultButtonAction(16);
        });
        for (auto mode : {Mode::Receiver, Mode::Cable, Mode::Bluetooth}) {
            Mock m;
            m.connection = mode;
            Protocol p(m);
            auto reply = [&](const Block& b) {
                if (mode == Mode::Receiver)
                    m.read(b);
                else
                    m.replies.push_back(pack(b));
            };
            auto config = factoryD3;
            config[8] = 3;
            config[9] = mode == Mode::Bluetooth ? 0xEE : mode == Mode::Receiver ? 0x81 : 0x02;
            config[10] = 5;
            config[14] = 77;
            config[15] = 9;
            config[16] = 12;
            config[12] = 0x84;
            config[0x34] = 2;
            config[0x35] = 1;
            config[0x28] = 120;
            config[0x2C] = 60;
            config[0x3D] = 0xAB;
            auto command = buildGeneralWrite(config, defaultParameters(config));
            auto after = command;
            after[0] = 0xD3;
            after[7] = 0x2C;
            require(command[8] == 3 && command[9] == config[9] && command[12] == 0x80 &&
                        command[0x3D] == 0xAB,
                    "reset parameters preserve profile, rate and reserved bits");
            require(command[10] == 2 && command[14] == 12 && command[15] == 1 && command[16] == 1 &&
                        command[0x28] == 20 && command[0x2C] == 20,
                    "reset known D3 values");
            reply(config);
            if (mode == Mode::Receiver)
                m.ready(false);
            reply(after);
            Block verified{};
            require(p.resetParameters(config, &verified) && verified == after, "reset D3 verified");
            reply(after);
            require(!p.resetParameters(after, &verified), "reset D3 no-op");
            reply(after);
            rejects([&] {
                p.resetParameters(config);
            });
            auto d4after = dpiReset;
            d4after[0] = 0xD4;
            reply(after);
            reply(customDpi);
            reply(after);
            if (mode == Mode::Receiver)
                m.ready(false);
            reply(d4after);
            reply(after);
            require(p.resetDpi(customDpi, &verified) && verified == d4after, "reset DPI verified");
            reply(after);
            reply(d4after);
            require(!p.resetDpi(d4after, &verified), "reset DPI no-op");
            reply(after);
            reply(d4after);
            rejects([&] {
                p.resetDpi(customDpi);
            });
            for (auto slot : ApexButtonSlots) {
                auto changed = factoryD0;
                if (slot == 0) {
                    std::copy_n(factoryD0.begin(), 4, changed.begin() + 4);
                }
                const ButtonAction a{3, 0, 0xE2, 0};
                std::copy(a.begin(), a.end(), changed.begin() + 4 * slot);
                auto restored = changed;
                auto def = defaultButtonAction(slot);
                std::copy(def.begin(), def.end(), restored.begin() + 4 * slot);
                reply(after);
                reply(changed);
                reply(changed);
                reply(after);
                if (mode == Mode::Receiver)
                    m.ready(false);
                reply(restored);
                reply(restored);
                reply(after);
                require(p.resetButton(3, changed, slot), "reset each physical control");
                reply(after);
                reply(restored);
                reply(restored);
                require(!p.resetButton(3, restored, slot), "reset button no-op");
            }
            require(m.replies.empty() &&
                        std::count_if(m.sent.begin(), m.sent.end(),
                                      [](const Report& r) {
                                          return r[1] == 0x53;
                                      }) == 1 &&
                        std::count_if(m.sent.begin(), m.sent.end(),
                                      [](const Report& r) {
                                          return r[1] == 0x54;
                                      }) == 1 &&
                        std::count_if(m.sent.begin(), m.sent.end(),
                                      [](const Report& r) {
                                          return r[1] == 0x50;
                                      }) == 7,
                    "partial resets single verified writes");
            require(std::none_of(m.sent.begin(), m.sent.end(),
                                 [](const Report& r) {
                                     return r[1] == 2 || r[1] == 0xAC;
                                 }),
                    "partial reset never factory resets or erases TFT");
        }
        {
            const Block ad{0xAD, 1, 0, 2, 0};
            const auto erase = pack(Block{0xAC, 0, 0, 0, 0, 0, 0, 0x53});
            Mock m;
            m.replies.push_back(pack(ad));
            m.replies.push_back(pack(Block{0xAC, 0xAA, 0xAA, 0x55, 0x55}));
            Protocol p(m);
            p.clearTftImages();
            require(m.sent.size() == 2 && m.sent[1] == erase && m.delays.back() == 55000,
                    "official TFT clear exact ACK and wait");
            Mock fail;
            fail.replies.push_back(pack(ad));
            fail.replies.push_back(erase);
            Protocol q(fail);
            rejects([&] {
                q.clearTftImages();
            });
            require(fail.sent.size() == 2 && fail.sent[1] == erase, "bad clear ACK no retry");
            Mock pre;
            pre.replies.push_back(pack(Block{0xAD}));
            Protocol r(pre);
            rejects([&] {
                r.clearTftImages();
            });
            require(pre.sent.size() == 1, "TFT preflight fails before erase");
            for (auto mode : {Mode::Cable, Mode::Bluetooth}) {
                Mock wrong;
                wrong.connection = mode;
                Protocol w(wrong);
                rejects([&] {
                    w.clearTftImages();
                });
                require(wrong.sent.empty(), "no mouse erase");
            }
        }
        const auto resetPacket = pack(Block{0x02, 0, 0, 0, 0, 0, 0, 0xFD});
        const auto resetBt = packBluetooth(resetPacket);
        require(resetBt[0] == 6 && resetBt[1] == 0x55 && resetBt[2] == 2 && resetBt[9] == 0xFD &&
                    std::all_of(resetBt.begin() + 10, resetBt.end(),
                                [](auto x) {
                                    return x == 0;
                                }),
                "exact BLE reset frame");
        for (auto mode : {Mode::Receiver, Mode::Cable, Mode::Bluetooth}) {
            Mock m;
            m.connection = mode;
            auto reply = [&](const Block& b) {
                if (mode == Mode::Receiver)
                    m.read(b);
                else
                    m.replies.push_back(pack(b));
            };
            auto before = factoryD3;
            before[10] = 5;
            reply(before);
            if (mode == Mode::Receiver)
                m.ready(false);
            reply(factoryD3);
            for (unsigned i = 0; i < 8; ++i) {
                auto dp = factoryDpi;
                dp[1] = static_cast<std::uint8_t>(i);
                dp[7] = static_cast<std::uint8_t>(0x2B - i);
                reply(dp);
                reply(factoryD0);
                reply(factoryD0);
            }
            reply(factoryD3);
            Protocol pr(m);
            require(pr.factoryReset() == factoryD3, "verified reset");
            require(m.replies.empty(), "all verification responses consumed");
            require(std::count(m.sent.begin(), m.sent.end(), resetPacket) == 1,
                    "one exact reset write");
            require(std::all_of(m.sent.begin(), m.sent.end(),
                                [](const Report& x) {
                                    return x[1] == 0x02 || x[1] == 0xD3 || x[1] == 0xD4 ||
                                           x[1] == 0xD0 || x[1] == 0xF7 || x[1] == 0xFC;
                                }),
                    "reset path no FE/F6 or other writes");
            for (unsigned i = 0; i < 8; ++i) {
                require(std::count(m.sent.begin(), m.sent.end(),
                                   pack(probeRequest(Probe::Dpi, i))) == 1,
                        "each DPI profile verified");
                require(std::count(m.sent.begin(), m.sent.end(),
                                   pack(probeRequest(Probe::Buttons, i))) == 2,
                        "each button profile verified twice");
            }
            Mock failure;
            failure.connection = mode;
            if (mode == Mode::Receiver) {
                failure.read(before);
                failure.ready(false);
                failure.read(before);
            } else {
                failure.replies.push_back(pack(before));
                failure.replies.push_back(pack(before));
            }
            Protocol badReset(failure);
            rejects([&] {
                badReset.factoryReset();
            });
            require(std::count(failure.sent.begin(), failure.sent.end(), resetPacket) == 1,
                    "no repeat reset on verification failure");
            for (bool wrongDpi : {true, false}) {
                Mock mismatch;
                mismatch.connection = mode;
                auto add = [&](const Block& b) {
                    if (mode == Mode::Receiver)
                        mismatch.read(b);
                    else
                        mismatch.replies.push_back(pack(b));
                };
                add(before);
                if (mode == Mode::Receiver)
                    mismatch.ready(false);
                add(factoryD3);
                auto dp = factoryDpi;
                auto buttons = factoryD0;
                if (wrongDpi)
                    dp[8] ^= 1;
                else
                    buttons[14] = 0xE2;
                add(dp);
                if (!wrongDpi) {
                    add(buttons);
                    add(buttons);
                }
                Protocol wrong(mismatch);
                rejects([&] {
                    wrong.factoryReset();
                });
                require(std::count(mismatch.sent.begin(), mismatch.sent.end(), resetPacket) == 1,
                        "DPI/button mismatch never repeats reset");
            }
            Mock offline;
            offline.connection = mode;
            Protocol absent(offline);
            rejects([&] {
                absent.factoryReset();
            });
            require(std::count(offline.sent.begin(), offline.sent.end(), resetPacket) == 0,
                    "preflight failure never resets");
        }
        std::cout
            << "Protocol tests OK: reset, clock, 7 rates, exact routing, preservation, invalid responses, no-op, bounded retries, D0 decoding and recovery, D3/D4/profile decoding.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
