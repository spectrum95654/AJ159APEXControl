#include "Text.h"
#include "App.h"
#include "Hid.h"
#include "Decode.h"
#include "Automation.h"
#include "DeviceManager.h"
#include "Macro.h"
#include <sstream>
#include <iomanip>
#include <cwchar>
namespace aj159apexcontrol {
namespace {

std::wstring hexBlock(const Block& b){std::wostringstream s;s<<std::uppercase<<std::hex<<std::setfill(L'0');for(unsigned i=0;i<b.size();++i){if(i%16==0)s<<std::setw(2)<<i<<L": ";s<<std::setw(2)<<static_cast<unsigned>(b[i])<<(i%16==15?L"\r\n":L" ");}return s.str();}
std::wstring clock(Protocol& p){SYSTEMTIME t{};GetLocalTime(&t);p.syncClock(t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);wchar_t b[96]{};swprintf_s(b,L"Hora local enviada: %04u-%02u-%02u %02u:%02u:%02u",static_cast<unsigned>(t.wYear),static_cast<unsigned>(t.wMonth),static_cast<unsigned>(t.wDay),static_cast<unsigned>(t.wHour),static_cast<unsigned>(t.wMinute),static_cast<unsigned>(t.wSecond));return b;}
std::wstring statusText(Mode mode,const Block& b,std::optional<unsigned> battery){
    const auto label=mode==Mode::Receiver?L"F7 (estado bruto):\r\n":L"77 (estado Bluetooth):\r\n";
    return label+hexBlock(b)+L"Batería: "+(battery?std::to_wstring(*battery)+L" % (última respuesta HID válida)":L"No disponible / respuesta no válida")+L"\r\n";
}
std::wstring d3Text(const Block& b){return L"D3 (configuración):\r\n"+hexBlock(b)+describeD3(b);}
std::wstring probeText(Protocol& p,Probe probe,unsigned profile=0){
    Block b{};StableButtons stable{};
    if(probe==Probe::Buttons){stable=p.readStableButtons(profile);b=stable.block;}else b=p.readProbe(probe,profile);
    std::wostringstream s;s<<std::uppercase<<std::hex<<static_cast<unsigned>(probe)<<L" (lectura):\r\n"<<hexBlock(b)<<std::dec;
    try{
        if(probe==Probe::Buttons){s<<L"Lecturas D0: "<<stable.attempts<<L"\r\n";if(!stable.consistent)throw std::runtime_error("D0 inconsistente o mezclado con F7; no se interpreta.");
            const auto active=p.readBlock();if(active[8]!=profile)throw std::runtime_error("No se pudo confirmar el perfil de D0; no se interpreta.");
            s<<L"Perfil: "<<profile+1<<L"; dos lecturas consecutivas coincidentes.\r\n"<<describeButtons(b);
        }else if(probe==Probe::Dpi)s<<describeDpi(b,profile);else s<<describeProfile(b);
    }catch(const std::exception& e){s<<L"Advertencia: "<<widen(e.what())<<L"\r\n";}
    return s.str();
}
template<class F> void append(std::wstring& out,const wchar_t* label,F f){try{out+=f();}catch(const std::exception& e){out+=std::wstring(label)+L": ERROR: "+widen(e.what())+L"\r\n";}out+=L"\r\n";}
}
std::wstring execute(const std::wstring& cmd,int hz,Mode mode,int* observedRate,std::optional<unsigned>* observedBattery){
    if(observedBattery)observedBattery->reset();
    if(cmd==L"--enable-clock-task"){enableClockTask();return L"Tarea activada. Se ejecuta al iniciar sesión, reanudar y desbloquear. Usa Sincronizar ahora para la primera prueba.";}
    if(cmd==L"--disable-clock-task"){disableClockTask();return L"Tarea AJ159APEXControl eliminada (o ya ausente).";}
    if(cmd!=L"--list"&&cmd!=L"--sync-clock"&&cmd!=L"--get-rate"&&cmd!=L"--set-rate"&&cmd!=L"--status"&&cmd!=L"--diagnostic"&&cmd!=L"--get-d3"&&cmd!=L"--get-dpi"&&cmd!=L"--get-buttons"&&cmd!=L"--get-profile"&&cmd!=L"--diagnostic-all"&&cmd!=L"--set-debounce"&&cmd!=L"--set-profile"&&cmd!=L"--set-dpi1"&&cmd!=L"--mute-forward"&&cmd!=L"--restore-forward"&&cmd!=L"--firmware"&&cmd!=L"--identity"&&cmd!=L"--device-info"&&cmd!=L"--tft-info") throw std::runtime_error("Comando desconocido.");
    // Reject unsupported operations before opening an HID handle.
    if(cmd==L"--status"&&!supportsBattery(mode))return L"USB cableado: batería no disponible.";
    if((cmd==L"--get-rate"&&!supportsRate(mode))||(cmd==L"--set-rate"&&!supportsRate(mode,hz)))throw std::runtime_error("Frecuencia no habilitada en este transporte.");
    if(cmd==L"--firmware"&&!supportsFirmwareRead(mode))throw std::runtime_error("Versión por receptor pendiente de validación.");
    OperationLock lock;
    if(cmd==L"--list"){
        std::wostringstream s;auto list=enumerate(true);s<<L"Interfaces HID presentes: "<<list.size()<<L"\r\nDiagnostico de metadatos; no se envian reportes HID.\r\nEl bus se infiere de la jerarquía PnP.\r\n\r\n";
        for(const auto& d:list){s<<L"["<<d.bus<<L"] "<<d.name<<L"\r\n"<<std::hex<<std::uppercase<<std::setfill(L'0');
            if(d.attributes)s<<L"VID:"<<std::setw(4)<<d.vid<<L" PID:"<<std::setw(4)<<d.pid<<L" Versión:"<<std::setw(4)<<d.version<<L" ";else s<<L"VID/PID no disponibles ";
            if(d.caps)s<<L"Page:"<<std::setw(4)<<d.page<<L" Usage:"<<std::setw(4)<<d.usage<<std::dec<<L" Feature:"<<d.feature<<L" Input:"<<d.input<<L" Output:"<<d.output;else s<<std::dec<<L"Capacidades no disponibles (Win32: "<<d.error<<L")";
            s<<L"\r\nInstancia: "<<d.instance<<L"\r\nRuta: "<<d.path<<L"\r\n\r\n";
        }return s.str();
    }
    if(cmd==L"--sync-clock"||cmd==L"--tft-info")mode=Mode::Receiver;
    Hid h(mode);Protocol p(h);
    if(cmd==L"--tft-info"){
        const auto b=p.readTftVersion();
        const auto version=[](unsigned v){return v==0||v==0xFFFF?std::wstring(L"No confirmada"):std::to_wstring(v);};
        return L"Base TFT (AD, solo lectura)\r\nTFT: "+version(readLe16(b,1))+L"\r\nFlash: "+version(readLe16(b,3))+L"\r\nValores enteros brutos; formato comercial pendiente de validar.\r\n"+hexBlock(b);
    }
    const std::wstring transport=modeName(mode);
    const auto changed=[](bool v){return v?L"VERIFICADO por relectura.":L"Ya configurado; sin escritura.";};
    if(cmd==L"--set-debounce"){if(hz<1||hz>10)throw std::runtime_error("Debounce: 1-10 ms.");return changed(p.setDebounce(static_cast<unsigned>(hz)));}
    if(cmd==L"--set-profile"){if(hz<1||hz>8)throw std::runtime_error("Perfil: 1-8.");return changed(p.setProfile(static_cast<unsigned>(hz-1)));}
    if(cmd==L"--set-dpi1"){if(hz<0||!validDpi(static_cast<unsigned>(hz)))throw std::runtime_error("DPI 1: 50-42000, pasos de 50.");return changed(p.setDpi(0,static_cast<unsigned>(hz)));}
    if(cmd==L"--mute-forward"||cmd==L"--restore-forward")return changed(p.setForward(cmd==L"--mute-forward"));
    std::optional<Block> lastStatus;
    const auto identityText=[&](){const auto b=p.identity();return L"Identificador interno candidato: ID"+std::to_wstring(decodeIdentity(b))+L"\r\n8F (identidad):\r\n"+hexBlock(b);};
    const auto firmwareText=[&](){const auto b=mode==Mode::Bluetooth&&lastStatus?*lastStatus:p.firmware();const auto v=decodeFirmware(b,mode);const auto lo=v&255u;return L"Versión candidata: "+std::to_wstring(v>>8)+L"."+(lo<10?L"0":L"")+std::to_wstring(lo)+L"\r\n"+hexBlock(b);};
    if(cmd==L"--identity")return identityText();
    if(cmd==L"--firmware")return firmwareText();
    const auto status=[&]()->std::wstring{
        if(!supportsBattery(mode))return L"Batería USB: no disponible.\r\n";
        const auto b=p.status();lastStatus=b;const auto battery=batteryPercent(mode,b);
        if(observedBattery)*observedBattery=battery;
        return statusText(mode,b,battery);
    };
    if(cmd==L"--device-info"){
        std::wstring out=transport+L"\r\nAJ159 APEX - información de solo lectura.\r\n";
        append(out,L"Estado",status);
        append(out,L"Identidad",identityText);
        if(supportsFirmwareRead(mode))append(out,L"Firmware",firmwareText);
        else out+=L"Firmware por receptor: pendiente de validación.\r\n";
        return out+L"Referencia observada en la aplicación AJAZZ: ID1755_V302 (no es una lectura de este dispositivo).\r\n";
    }
    const auto profileText=[&]()->std::wstring{if(mode==Mode::Receiver)return probeText(p,Probe::Profile);return L"Perfil activo (D3): "+std::to_wstring(p.readBlock()[8]+1)+L" de 8\r\n";};
    if(cmd==L"--sync-clock")return clock(p);
    if(cmd==L"--get-rate") {
        const int rate=p.readRate();
        if(observedRate)*observedRate=rate;
        return L"Frecuencia almacenada: "+std::to_wstring(rate)+L" Hz. No es una medición efectiva."+(mode==Mode::Cable?std::wstring(L" Máximo USB: 1000 Hz."):std::wstring());
    }
    if(cmd==L"--set-rate"){const bool changed=p.setRate(hz);if(observedRate)*observedRate=hz;return std::to_wstring(hz)+L" Hz - "+(changed?L"VERIFICADO: frecuencia y otros bytes de datos D3.":L"Ya configurado; sin escritura.");}
    if(cmd==L"--status")return transport+L"\r\n"+status();
    if(cmd==L"--get-d3")return d3Text(p.readBlock());
    if(cmd==L"--get-profile")return profileText();
    if(cmd==L"--get-dpi"||cmd==L"--get-buttons"){const auto b=p.readBlock();return L"Perfil solicitado: "+std::to_wstring(b[8]+1)+L"\r\n"+probeText(p,cmd==L"--get-dpi"?Probe::Dpi:Probe::Buttons,b[8]);}
    if(cmd==L"--diagnostic"||cmd==L"--diagnostic-all"){
        std::wstring out=transport+L"\r\n";append(out,L"Estado",status);
        Block b{};bool ready=false;append(out,L"D3",[&]{b=p.readBlock();ready=true;return d3Text(b);});
        if(cmd==L"--diagnostic-all"&&ready){append(out,L"D4",[&]{return probeText(p,Probe::Dpi,b[8]);});append(out,L"D0",[&]{return probeText(p,Probe::Buttons,b[8]);});append(out,L"Perfil",profileText);}
        else if(cmd==L"--diagnostic-all")out+=L"Consultas experimentales omitidas: no hay D3 válido.\r\n";
        return out;
    }
    throw std::runtime_error("Comando desconocido.");
}
std::wstring restoreFactory(Mode mode,bool auditMacros){
    OperationLock lock;Hid h(mode);Protocol p(h);
    std::array<MacroBytes,MacroSlots> before{};
    auto stableMacro=[&](unsigned slot){const auto raw=p.readMacro(slot);if(p.readMacro(slot)!=raw)throw std::runtime_error("Dos lecturas del slot macro no coinciden.");return raw;};
    if(auditMacros){if(mode==Mode::Bluetooth)throw std::runtime_error("Auditoría de macros BLE no disponible.");try{for(unsigned i=0;i<MacroSlots;++i)before[i]=stableMacro(i);}catch(const std::exception& e){throw std::runtime_error(std::string("Auditoría previa falló; no se ejecutó el reset. ")+e.what());}}
    const auto restored=p.factoryReset();
    std::wstring out=L"RESET VERIFICADO por relectura.\r\nD3 y los ocho perfiles D4/D0 coinciden con las referencias de fábrica.\r\nRuta Reset sin FE 40 ni F6 05. No se escribió en la base TFT.\r\n";
    if(auditMacros){unsigned unchanged=0,changed=0,emptied=0,unknown=0,initialNonempty=0;for(unsigned i=0;i<MacroSlots;++i){try{const auto after=stableMacro(i);const bool hadEvents=!decodeMacro(before[i]).events.empty();const bool hasEvents=!decodeMacro(after).events.empty();initialNonempty+=hadEvents;if(after==before[i])++unchanged;else ++changed;if(hadEvents&&!hasEvents)++emptied;out+=L"Macro "+std::to_wstring(i+1)+L": "+(after==before[i]?L"igual":hadEvents&&!hasEvents?L"sin eventos tras reset":L"cambió")+L"\r\n";}catch(const std::exception&){++unknown;out+=L"Macro "+std::to_wstring(i+1)+L": no concluyente\r\n";}}
        out+=L"Macros: "+std::to_wstring(unchanged)+L" iguales, "+std::to_wstring(changed)+L" diferentes, "+std::to_wstring(emptied)+L" vaciadas, "+std::to_wstring(unknown)+L" no concluyentes.\r\n";if(!initialNonempty)out+=L"No se identificaron macros con eventos antes del reset: no demuestra que el reset las borre.\r\n";
    }else out+=L"Macros no auditadas.\r\n";
    return out+L"\r\n"+d3Text(restored);
}
int autoClock(){for(int n=0;n<12;++n){try{execute(L"--sync-clock");return 0;}catch(const std::exception&){if(n<11)Sleep(5000);}}return 1;}
}
