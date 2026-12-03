#include "DeviceManager.h"
#include "Hid.h"
#include <algorithm>
namespace aj159apexcontrol {
const wchar_t* modeName(Mode mode) noexcept {
    switch(mode){case Mode::Cable:return L"USB cableado";case Mode::Bluetooth:return L"Bluetooth LE";default:return L"2.4 GHz";}
}
Devices detectDevices(bool probe){
    Devices result;
    const auto list=enumerate();
    for(const auto& d:list) for(auto mode:{Mode::Receiver,Mode::Cable,Mode::Bluetooth})
        if(matchesMode(d,mode)) ++result.count[static_cast<unsigned>(mode)];
    if(!probe||std::none_of(result.count.begin(),result.count.end(),[](unsigned n){return n!=0;})||
       std::any_of(result.count.begin(),result.count.end(),[](unsigned n){return n>1;})){
        chooseDevice(result,[](Mode){return false;});
        return result;
    }
    // Refuse automatic selection when multiple interfaces of one transport exist.
    OperationLock lock;
    chooseDevice(result,[&](Mode mode){
        try{
            Hid h(mode,list);Protocol p(h);
            if(mode==Mode::Cable){const auto d3=p.readBlock();try{result.rate=decode(d3);}catch(const std::exception&){}return true;}
            if(mode==Mode::Receiver){
                const auto status=p.status();
                if(!looksLikeStatus(status))return false;
                // A cached F7 alone does not prove that the mouse is reachable.
                const auto d3=p.readBlock();
                try{result.rate=decode(d3);}catch(const std::exception&){}
                result.battery=batteryPercent(mode,status);
                return true;
            }
            const auto status=p.status();
            if(status[0]!=0x77)return false;
            result.battery=batteryPercent(mode,status);
            return true;
        }catch(const std::exception&){return false;}
    });
    return result;
}
std::optional<int> readDeviceRate(Mode mode){
    if(!supportsRate(mode))return std::nullopt;
    OperationLock lock;Hid h(mode);Protocol p(h);return p.readRate();
}
std::optional<unsigned> readDeviceBattery(Mode mode){
    if(!supportsBattery(mode))return std::nullopt;
    OperationLock lock;Hid h(mode);Protocol p(h);
    return batteryPercent(mode,p.status());
}
}
