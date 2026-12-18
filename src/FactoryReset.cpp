#include "Protocol.h"
#include <algorithm>
#include <string>

namespace aj159apexcontrol {
namespace {
// Captured after the manufacturer's reset on the tested AJ159 APEX.
// Comparison only: these blocks are NEVER transmitted as writes.
constexpr Block factoryD3{
    0xD3,0x00,0x00,0x00,0x00,0x00,0x00,0x2C,0x00,0x01,0x02,0x00,0x00,0x00,0x0C,0x01,
    0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x03,0x03,0x04,0x00,0xFF,0xFF,0xFF,0x00,
    0x01,0x00,0x00,0x00,0xFF,0xFF,0xFF,0x00,0x14,0x00,0x05,0x00,0x14,0x00,0x05,0x00,
    0x00,0x00,0x64,0x64,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};
constexpr Block factoryDpi{
    0xD4,0x00,0x01,0x06,0x00,0x00,0x00,0x2B,0x90,0x01,0x20,0x03,0xB0,0x04,0x40,0x06,
    0x60,0x09,0x80,0x0C,0x00,0x00,0x00,0x00,0x90,0x01,0x20,0x03,0xB0,0x04,0x40,0x06,
    0x60,0x09,0x80,0x0C,0x00,0x00,0x00,0x00,0xFF,0x00,0x00,0x00,0xFF,0x00,0x00,0x00,
    0xFF,0x00,0xFF,0xFF,0xFF,0xFF,0x00,0xFF,0x00,0xFF,0xFF,0x00,0xFF,0xFF,0xFF,0xFF
};
constexpr Block factoryD0{
    0x01,0x00,0xF0,0x00,0x01,0x00,0xF1,0x00,0x01,0x00,0xF2,0x00,0x01,0x00,0xF4,0x00,
    0x01,0x00,0xF3,0x00,0x14,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x01,0x00,0xF9,0x01,0x01,0x00,0xF9,0xFF,0x01,0x00,0xF5,0x01,0x01,0x00,0xF5,0xFF
};
 }
ButtonAction defaultButtonAction(unsigned slot){
    if(!writableButtonSlot(slot))throw std::runtime_error("Botón reservado.");
    ButtonAction a{};std::copy_n(factoryD0.begin()+4*slot,4,a.begin());return a;
}
Block buildDpiReset(const Block& current){
    // Official _l descriptor and Reset all DPIs handler: retain current colors.
    auto levels=readDpiTable(current);const auto defaults=readDpiTable(factoryDpi);
    for(unsigned i=0;i<8;++i){levels[i].x=defaults[i].x;levels[i].y=defaults[i].y;}
    return buildDpiTableWrite(current,current[1],levels,factoryDpi[2]);
}
GeneralValues defaultParameters(const Block& current){
    GeneralValues values{};
    for(unsigned i=0;i<GeneralFields.size();++i)values[i]=settingValue(GeneralFields[i]==Setting::Profile?current:factoryD3,GeneralFields[i]);
    return values;
}
bool Protocol::resetButton(unsigned profile,const Block& snapshot,unsigned slot){return applyButton(profile,snapshot,slot,defaultButtonAction(slot));}
bool Protocol::resetDpi(const Block& snapshot,Block* verified){return applyDpiCommand(snapshot,buildDpiReset(snapshot),verified);}
bool Protocol::resetParameters(const Block& snapshot,Block* verified){
    // D3 parameters only: retain active profile, report rate and unknown bytes.
    return applyGeneral(snapshot,defaultParameters(snapshot),verified);
}
void Protocol::clearTftImages(){
    // qpa.setFlashChipErase is the official Clear Screen handler. Only direct
    // APEX base (Hid Receiver verifies VID/PID/usage), never routed to mouse.
    readTftVersion();
    try {
        send({0xAC,0,0,0,0,0,0,0x53});io.delay(150);
        const auto ack=receive();
        if(ack[0]!=0xAC||ack[1]!=0xAA||ack[2]!=0xAA||ack[3]!=0x55||ack[4]!=0x55)
            throw std::runtime_error("AC sin confirmación AA AA 55 55.");
        // Official UI waits ~55 s after acceptance. Not device completion proof.
        io.delay(55000);
    }catch(const std::exception& e){throw std::runtime_error(std::string("Borrado TFT intentado, resultado no confirmado. No repitas automáticamente. ")+e.what());}
}
Block Protocol::factoryReset(){
    // Read-only preflight using the SAME no-FE/F6 path as verification.
    // If it fails, no destructive command has been issued.
    readConfig(false);
    if(io.mode()==Mode::Receiver)waitReady(false);
    try {
        send({0x02,0,0,0,0,0,0,0xFD});
        // Captured USB completion ~117 ms; BLE ~159 ms. Allow margin.
        // BLE receive already discards asynchronous 66 notices when reading D3.
        io.delay(350);
        const auto restored=readConfig(false);
        if(restored!=factoryD3)throw std::runtime_error("D3 difiere de la referencia de fábrica capturada.");
        for(unsigned profile=0;profile<8;++profile){
            const auto dpi=query(probeRequest(Probe::Dpi,profile),false);
            // Profile 1 is the captured raw reference. Other profiles are
            // checked against the same DPI defaults, not unverified headers.
            if(dpi[0]!=0xD4||dpi[1]!=profile||dpi[2]!=factoryDpi[2]||
               !std::equal(dpi.begin()+8,dpi.end(),factoryDpi.begin()+8))
                throw std::runtime_error("D4 perfil "+std::to_string(profile+1)+" difiere de la referencia DPI de fábrica del perfil 1.");
            const auto buttons=stableButtons(profile,false);
            if(!buttons.consistent||buttons.block!=factoryD0)
                throw std::runtime_error("D0 perfil "+std::to_string(profile+1)+" no coincide con la referencia de fábrica.");
        }
        if(readConfig(false)!=restored)throw std::runtime_error("D3 cambió durante la verificación.");
        return restored;
    }catch(const std::exception& e){
        throw std::runtime_error(std::string("Restauración intentada; resultado no confirmado. No repitas la operación sin verificar. ")+e.what());
    }
}
}
