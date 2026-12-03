#include "App.h"
#include "Hid.h"
#include "Automation.h"
#include <sstream>
#include <iomanip>
#include <cwchar>
namespace aj159apexcontrol {
namespace {
std::wstring hexBlock(const Block& b){std::wostringstream s;s<<std::uppercase<<std::hex<<std::setfill(L'0');for(unsigned i=0;i<b.size();++i){if(i%16==0)s<<std::setw(2)<<i<<L": ";s<<std::setw(2)<<static_cast<unsigned>(b[i])<<(i%16==15?L"\r\n":L" ");}return s.str();}
std::wstring clock(Protocol& p){SYSTEMTIME t{};GetLocalTime(&t);p.syncClock(t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);wchar_t b[96]{};swprintf_s(b,L"Hora local enviada: %04u-%02u-%02u %02u:%02u:%02u",static_cast<unsigned>(t.wYear),static_cast<unsigned>(t.wMonth),static_cast<unsigned>(t.wDay),static_cast<unsigned>(t.wHour),static_cast<unsigned>(t.wMinute),static_cast<unsigned>(t.wSecond));return b;}
}
std::wstring execute(const std::wstring& cmd,int hz){
    if(cmd==L"--enable-clock-task"){enableClockTask();return L"Tarea activada. Se ejecuta al iniciar sesion, reanudar y desbloquear. Usa Sincronizar ahora para la primera prueba.";}
    if(cmd==L"--disable-clock-task"){disableClockTask();return L"Tarea AJ159APEXControl eliminada (o ya ausente).";}
    if(cmd!=L"--list"&&cmd!=L"--sync-clock"&&cmd!=L"--get-rate"&&cmd!=L"--set-rate"&&cmd!=L"--status"&&cmd!=L"--diagnostic") throw std::runtime_error("Comando desconocido.");
    OperationLock lock;
    if(cmd==L"--list"){std::wostringstream s;auto list=enumerate();s<<L"Interfaces AJAZZ accesibles: "<<list.size()<<L"\r\n";for(const auto& d:list){s<<std::hex<<std::uppercase<<L"VID:3151 PID:5007 Page:"<<d.page<<L" Usage:"<<d.usage<<L" Version USB:"<<d.version<<std::dec<<L" Feature:"<<d.feature<<L" Input:"<<d.input<<L" Output:"<<d.output<<L"\r\n"<<d.path<<L"\r\n";}return s.str();}
    Hid h;Protocol p(h);
    if(cmd==L"--sync-clock")return clock(p);
    if(cmd==L"--get-rate")return L"Frecuencia configurada: "+std::to_wstring(p.readRate())+L" Hz";
    if(cmd==L"--set-rate"){const bool changed=p.setRate(hz);return std::to_wstring(hz)+L" Hz - "+(changed?L"VERIFICADO: frecuencia y otros bytes de datos D3.":L"Ya configurado; sin escritura.");}
    if(cmd==L"--status")return L"F7 (datos brutos, sin interpretar bateria):\r\n"+hexBlock(p.status());
    if(cmd==L"--diagnostic"){const auto status=p.status();const auto b=p.readBlock();std::wstring rate;try{rate=std::to_wstring(decode(b))+L" Hz";}catch(const std::exception&){rate=L"Codigo desconocido";}return L"F7 (estado bruto):\r\n"+hexBlock(status)+L"\r\nD3 (configuracion; "+rate+L"):\r\n"+hexBlock(b);}
    throw std::runtime_error("Comando desconocido.");
}
int autoClock(){for(int n=0;n<12;++n){try{execute(L"--sync-clock");return 0;}catch(const std::exception&){if(n<11)Sleep(5000);}}return 1;}
}
