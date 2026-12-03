#include "App.h"
#include "Hid.h"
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
std::wstring d3Text(const Block& b){std::wstring rate;try{rate=std::to_wstring(decode(b))+L" Hz";}catch(const std::exception&){rate=L"Codigo desconocido";}return L"D3 (configuracion):\r\n"+hexBlock(b)+L"Frecuencia: "+rate+L"\r\nDebounce: "+std::to_wstring(b[10])+L" ms\r\nScroll Emulation: "+std::to_wstring(b[15])+L" ms\r\nPerfil D3 (indice bruto): "+std::to_wstring(b[8])+L"\r\n";}
std::wstring probeText(Protocol& p,Probe probe,unsigned profile=0){
    const auto b=p.readProbe(probe,profile);std::wostringstream s;
    s<<std::uppercase<<std::hex<<static_cast<unsigned>(probe)<<L" (consulta experimental):\r\n"<<hexBlock(b);
    if(b[0]!=static_cast<unsigned>(probe)){s<<L"Respuesta no identificada; no se interpreta. Opcode recibido: 0x"<<static_cast<unsigned>(b[0])<<L"\r\n";return s.str();}
    s<<std::dec;
    if(probe==Probe::Dpi){s<<L"DPI candidatos (verificar contra software oficial):\r\nIndice activo: "<<static_cast<unsigned>(b[2])<<L"; niveles: "<<static_cast<unsigned>(b[3])<<L"\r\n";
        for(unsigned i=0;i<8;++i)s<<L"Nivel "<<i+1<<L": X? "<<readLe16(b,8+2*i)<<L" / Y? "<<readLe16(b,24+2*i)<<L"\r\n";
    }else if(probe==Probe::Profile)s<<L"Perfil candidato (indice bruto): "<<static_cast<unsigned>(b[1])<<L"\r\n";
    return s.str();
}
template<class F> void append(std::wstring& out,const wchar_t* label,F f){try{out+=f();}catch(const std::exception& e){out+=std::wstring(label)+L": ERROR: "+widen(e.what())+L"\r\n";}out+=L"\r\n";}
}
std::wstring execute(const std::wstring& cmd,int hz){
    if(cmd==L"--enable-clock-task"){enableClockTask();return L"Tarea activada. Se ejecuta al iniciar sesion, reanudar y desbloquear. Usa Sincronizar ahora para la primera prueba.";}
    if(cmd==L"--disable-clock-task"){disableClockTask();return L"Tarea AJ159APEXControl eliminada (o ya ausente).";}
    if(cmd!=L"--list"&&cmd!=L"--sync-clock"&&cmd!=L"--get-rate"&&cmd!=L"--set-rate"&&cmd!=L"--status"&&cmd!=L"--diagnostic"&&cmd!=L"--get-d3"&&cmd!=L"--get-dpi"&&cmd!=L"--get-buttons"&&cmd!=L"--get-profile"&&cmd!=L"--diagnostic-all") throw std::runtime_error("Comando desconocido.");
    OperationLock lock;
    if(cmd==L"--list"){std::wostringstream s;auto list=enumerate();s<<L"Interfaces AJAZZ accesibles: "<<list.size()<<L"\r\n";for(const auto& d:list){s<<std::hex<<std::uppercase<<L"VID:3151 PID:5007 Page:"<<d.page<<L" Usage:"<<d.usage<<L" Version USB:"<<d.version<<std::dec<<L" Feature:"<<d.feature<<L" Input:"<<d.input<<L" Output:"<<d.output<<L"\r\n"<<d.path<<L"\r\n";}return s.str();}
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
