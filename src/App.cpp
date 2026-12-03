#include "App.h"
#include "Hid.h"
#include "Decode.h"
#include "Automation.h"
#include <sstream>
#include <iomanip>
#include <cwchar>
namespace aj159apexcontrol {
namespace {
std::wstring widen(const char* s){std::wstring w;while(*s)w+=static_cast<unsigned char>(*s++);return w;}
std::wstring hexBlock(const Block& b){std::wostringstream s;s<<std::uppercase<<std::hex<<std::setfill(L'0');for(unsigned i=0;i<b.size();++i){if(i%16==0)s<<std::setw(2)<<i<<L": ";s<<std::setw(2)<<static_cast<unsigned>(b[i])<<(i%16==15?L"\r\n":L" ");}return s.str();}
std::wstring clock(Protocol& p){SYSTEMTIME t{};GetLocalTime(&t);p.syncClock(t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);wchar_t b[96]{};swprintf_s(b,L"Hora local enviada: %04u-%02u-%02u %02u:%02u:%02u",static_cast<unsigned>(t.wYear),static_cast<unsigned>(t.wMonth),static_cast<unsigned>(t.wDay),static_cast<unsigned>(t.wHour),static_cast<unsigned>(t.wMinute),static_cast<unsigned>(t.wSecond));return b;}
std::wstring statusText(const Block& b){return L"F7 (estado bruto):\r\n"+hexBlock(b)+L"Bateria: "+(batteryAvailable(b)?std::to_wstring(b[2])+L" % (ultima respuesta HID valida)":L"No disponible / respuesta no valida")+L"\r\n";}
std::wstring d3Text(const Block& b){return L"D3 (configuracion):\r\n"+hexBlock(b)+describeD3(b);}
std::wstring probeText(Protocol& p,Probe probe,unsigned profile=0){
    Block b{};StableButtons stable{};
    if(probe==Probe::Buttons){stable=p.readStableButtons(profile);b=stable.block;}else b=p.readProbe(probe,profile);
    std::wostringstream s;s<<std::uppercase<<std::hex<<static_cast<unsigned>(probe)<<L" (lectura):\r\n"<<hexBlock(b)<<std::dec;
    try{
        if(probe==Probe::Buttons){s<<L"Lecturas D0: "<<stable.attempts<<L"\r\n";if(!stable.consistent)throw std::runtime_error("D0 inconsistente o mezclado con F7; no se interpreta.");
            const auto active=p.readProbe(Probe::Profile);if(active[0]!=0x85||active[1]!=profile)throw std::runtime_error("No se pudo confirmar el perfil de D0; no se interpreta.");
            s<<L"Perfil: "<<profile+1<<L"; dos lecturas consecutivas coincidentes.\r\n"<<describeButtons(b);
        }else if(probe==Probe::Dpi)s<<describeDpi(b,profile);else s<<describeProfile(b);
    }catch(const std::exception& e){s<<L"Advertencia: "<<widen(e.what())<<L"\r\n";}
    return s.str();
}
template<class F> void append(std::wstring& out,const wchar_t* label,F f){try{out+=f();}catch(const std::exception& e){out+=std::wstring(label)+L": ERROR: "+widen(e.what())+L"\r\n";}out+=L"\r\n";}
}
std::wstring execute(const std::wstring& cmd,int hz){
    if(cmd==L"--enable-clock-task"){enableClockTask();return L"Tarea activada. Se ejecuta al iniciar sesion, reanudar y desbloquear. Usa Sincronizar ahora para la primera prueba.";}
    if(cmd==L"--disable-clock-task"){disableClockTask();return L"Tarea AJ159APEXControl eliminada (o ya ausente).";}
    if(cmd!=L"--list"&&cmd!=L"--sync-clock"&&cmd!=L"--get-rate"&&cmd!=L"--set-rate"&&cmd!=L"--status"&&cmd!=L"--diagnostic"&&cmd!=L"--get-d3"&&cmd!=L"--get-dpi"&&cmd!=L"--get-buttons"&&cmd!=L"--get-profile"&&cmd!=L"--diagnostic-all") throw std::runtime_error("Comando desconocido.");
    OperationLock lock;
    if(cmd==L"--list"){
        std::wostringstream s;auto list=enumerate(true);s<<L"Interfaces HID presentes: "<<list.size()<<L"\r\nDiagnostico de metadatos; no se envian reportes HID.\r\nEl bus se infiere de la jerarquia PnP.\r\n\r\n";
        for(const auto& d:list){s<<L"["<<d.bus<<L"] "<<d.name<<L"\r\n"<<std::hex<<std::uppercase<<std::setfill(L'0');
            if(d.attributes)s<<L"VID:"<<std::setw(4)<<d.vid<<L" PID:"<<std::setw(4)<<d.pid<<L" Version:"<<std::setw(4)<<d.version<<L" ";else s<<L"VID/PID no disponibles ";
            if(d.caps)s<<L"Page:"<<std::setw(4)<<d.page<<L" Usage:"<<std::setw(4)<<d.usage<<std::dec<<L" Feature:"<<d.feature<<L" Input:"<<d.input<<L" Output:"<<d.output;else s<<std::dec<<L"Capacidades no disponibles (Win32: "<<d.error<<L")";
            s<<L"\r\nInstancia: "<<d.instance<<L"\r\nRuta: "<<d.path<<L"\r\n\r\n";
        }return s.str();
    }
    Hid h;Protocol p(h);
    if(cmd==L"--sync-clock")return clock(p);
    if(cmd==L"--get-rate")return L"Frecuencia configurada: "+std::to_wstring(p.readRate())+L" Hz";
    if(cmd==L"--set-rate"){const bool changed=p.setRate(hz);return std::to_wstring(hz)+L" Hz - "+(changed?L"VERIFICADO: frecuencia y otros bytes de datos D3.":L"Ya configurado; sin escritura.");}
    if(cmd==L"--status")return L"Base USB: accesible\r\n"+statusText(p.status());
    if(cmd==L"--get-d3")return d3Text(p.readBlock());
    if(cmd==L"--get-profile")return probeText(p,Probe::Profile);
    if(cmd==L"--get-dpi"||cmd==L"--get-buttons"){const auto b=p.readBlock();return L"Perfil D3 solicitado: "+std::to_wstring(b[8])+L"\r\n"+probeText(p,cmd==L"--get-dpi"?Probe::Dpi:Probe::Buttons,b[8]);}
    if(cmd==L"--diagnostic"||cmd==L"--diagnostic-all"){
        std::wstring out=L"Base USB: accesible\r\n";append(out,L"F7",[&]{return statusText(p.status());});
        Block b{};bool ready=false;append(out,L"D3",[&]{b=p.readBlock();ready=true;return d3Text(b);});
        if(cmd==L"--diagnostic-all"&&ready){append(out,L"D4",[&]{return probeText(p,Probe::Dpi,b[8]);});append(out,L"D0",[&]{return probeText(p,Probe::Buttons,b[8]);});append(out,L"85",[&]{return probeText(p,Probe::Profile);});}
        else if(cmd==L"--diagnostic-all")out+=L"Consultas experimentales omitidas: no hay D3 valido.\r\n";
        return out;
    }
    throw std::runtime_error("Comando desconocido.");
}
int autoClock(){for(int n=0;n<12;++n){try{execute(L"--sync-clock");return 0;}catch(const std::exception&){if(n<11)Sleep(5000);}}return 1;}
}
