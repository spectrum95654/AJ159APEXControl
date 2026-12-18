#include "Version.h"
#include "Text.h"
#include "App.h"
#include "Protocol.h"
#include "Settings.h"
#include "ExtraUi.h"
#include "Resource.h"
#include "DeviceManager.h"
#include "NativeUi.h"
#include <windows.h>
#include <dbt.h>
#include <hidsdi.h>
#include <shellapi.h>
#include <commdlg.h>
#include <commctrl.h>
#include <map>
#include <array>
#include <sstream>
#include <iomanip>
#include <string>
#include <string_view>
#include <algorithm>
#include <cwchar>
#include <exception>
#include <utility>
namespace {
using aj159apexcontrol::widen;
constexpr int Apply=102, Sync=103, Inspect=104, List=105, Enable=106, Disable=107, Rate=108, Output=109, Dpi=111, Buttons=112, Profile=113, All=114, Save=115, Compare=116, D3=117, ModeBox=118, DeviceInfo=124, GeneralEditor=126, DpiEditor=127, ButtonEditor=128, FactoryReset=129, RefreshButton=130, RateLabel=131, Credits=132, ToggleDiagnostics=133, DiagnosticGroup=134, TransportLabel=135, OutputLabel=136, HeaderLabel=137, TftInfo=138, TftEditor=139, MacroEditor=140, CountdownEditor=141;
using aj159apexcontrol::Mode;
HWND combo=nullptr,output=nullptr,modeBox=nullptr,connection=nullptr,clockStatus=nullptr,batteryLabel=nullptr,dpiLabel=nullptr,lodLabel=nullptr;
bool diagnosticsOpen=false;
constexpr int CompactWidth=610, ExpandedWidth=1114, ClientHeight=570;
HDEVNOTIFY notifications=nullptr;
std::optional<Mode> active;
constexpr UINT Refresh=WM_APP+1, Startup=WM_APP+2;
Mode selectedMode(){return active.value_or(Mode::Receiver);}
void showBattery(std::optional<unsigned> value){
    const bool visible=active&&aj159apexcontrol::supportsBattery(*active);
    const auto text=value?L"Batería: "+std::to_wstring(*value)+L" %":std::wstring(L"Batería: —");
    SetWindowTextW(batteryLabel,text.c_str());
    ShowWindow(batteryLabel,visible?SW_SHOW:SW_HIDE);
}
void showDpiLod(const aj159apexcontrol::Devices& d){
    std::wstring dpi=L"DPI: —",lod=L"LOD: —";
    if(active&&d.dpi){dpi=L"DPI: "+std::to_wstring(d.dpi->x);if(d.dpi->x!=d.dpi->y)dpi+=L"/"+std::to_wstring(d.dpi->y);}
    if(active&&d.lod){constexpr const wchar_t* values[]={L"0,7 mm",L"1 mm",L"2 mm"};lod=L"LOD: "+std::wstring(values[*d.lod]);}
    SetWindowTextW(dpiLabel,dpi.c_str());SetWindowTextW(lodLabel,lod.c_str());
}
void selectRate(int hz);
bool refreshDevices(HWND w,bool manualStatus=false){
    const auto previous=active;
    const auto n=SendMessageW(modeBox,CB_GETCURSEL,0,0);
    aj159apexcontrol::Devices devices;
    std::wstring status;
    try{
        devices=aj159apexcontrol::detectDevices(n==0,manualStatus);
        if(n==0)active=devices.active;
        else {const auto mode=n==1?Mode::Receiver:n==2?Mode::Cable:Mode::Bluetooth;
            active=devices.count[static_cast<unsigned>(mode)]==1?std::optional<Mode>(mode):std::nullopt;}
        status=active?std::wstring(aj159apexcontrol::modeName(*active)):devices.ambiguous?L"Varias interfaces; selección manual":L"Sin respuesta; mueve el mouse";
        status+=devices.base()?L" | Base: conectada":L" | Base: no disponible";
    }catch(const std::exception& e){active.reset();status=L"Detección: "+widen(e.what());}
    SetWindowTextW(connection,status.c_str());
    const bool updateDetails=manualStatus||previous!=active;
    if(active&&((n!=0&&updateDetails)||(n==0&&!manualStatus&&previous!=active))){
        try{auto summary=aj159apexcontrol::readDeviceSummary(*active);devices.battery=summary.battery;devices.rate=summary.rate;devices.lod=summary.lod;devices.dpi=summary.dpi;}
        catch(const std::exception&){devices.battery.reset();devices.rate.reset();devices.lod.reset();devices.dpi.reset();}
    }
    if(n==0||updateDetails||!active||!aj159apexcontrol::supportsBattery(*active))showBattery(devices.battery);
    if(updateDetails||!active)showDpiLod(devices);
    const bool rate=active&&aj159apexcontrol::supportsRate(*active);
    if(previous!=active||SendMessageW(combo,CB_GETCOUNT,0,0)==0){
        SendMessageW(combo,CB_RESETCONTENT,0,0);
        if(rate)for(int hz:aj159apexcontrol::Rates){if(!aj159apexcontrol::supportsRate(*active,hz))continue;auto t=std::to_wstring(hz);SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t.c_str()));}
    }
    if(rate&&(updateDetails||SendMessageW(combo,CB_GETCURSEL,0,0)==CB_ERR))selectRate(devices.rate.value_or(0));
    for(int id:{RateLabel,Rate,Apply}){const auto c=GetDlgItem(w,id);ShowWindow(c,rate?SW_SHOW:SW_HIDE);EnableWindow(c,rate);}
    for(int id:{Inspect,D3,Dpi,Buttons,Profile,All,DeviceInfo,GeneralEditor,DpiEditor,ButtonEditor,FactoryReset})EnableWindow(GetDlgItem(w,id),active.has_value());
    EnableWindow(GetDlgItem(w,Sync),devices.base());
    EnableWindow(GetDlgItem(w,TftInfo),devices.base());
    EnableWindow(GetDlgItem(w,TftEditor),devices.base());
    for(int id:{MacroEditor,CountdownEditor})EnableWindow(GetDlgItem(w,id),active&&*active!=Mode::Bluetooth);
    return previous==active;
}
std::wstring lastDiff=L"Realiza dos lecturas del mismo tipo para comparar.";
using Captures=std::map<std::wstring,aj159apexcontrol::Block>;
std::map<std::wstring,Captures> previous;
Captures parseCaptures(const std::wstring& text){
    Captures result;std::wistringstream in(text);std::wstring line,label;aj159apexcontrol::Block b{};unsigned rows=0;
    while(std::getline(in,line)){
        if(!line.empty()&&line.back()==L'\r')line.pop_back();
        if(line.size()>3 && line[2]==L' ' && line[3]==L'('){label=line.substr(0,2);rows=0;continue;}
        if(label.empty()||line.size()<4||line[2]!=L':')continue;
        std::wistringstream data(line);unsigned offset=0,v=0;wchar_t colon=0;
        if(!(data>>std::hex>>offset>>colon)||colon!=L':'||offset!=rows*16||rows>=4){label.clear();continue;}
        bool ok=true;for(unsigned i=0;i<16;++i){if(!(data>>v)||v>255){ok=false;break;}b[offset+i]=static_cast<std::uint8_t>(v);}
        if(!ok){label.clear();continue;}if(++rows==4){result[label]=b;label.clear();}
    }return result;
}
std::wstring diff(const Captures& a,const Captures& b){
    std::wostringstream s;s<<L"Comparación con la lectura anterior del mismo tipo:\r\n"<<std::uppercase<<std::hex<<std::setfill(L'0');
    bool matched=false;for(const auto& item:b){auto it=a.find(item.first);if(it==a.end())continue;matched=true;s<<item.first<<L":\r\n";bool changed=false;for(unsigned i=0;i<64;++i)if(it->second[i]!=item.second[i]){changed=true;s<<L"  0x"<<std::setw(2)<<i<<L": "<<std::setw(2)<<unsigned(it->second[i])<<L" -> "<<std::setw(2)<<unsigned(item.second[i])<<L"\r\n";}if(!changed)s<<L"  Sin cambios.\r\n";}if(!matched)s<<L"No hay bloques comunes.\r\n";return s.str();
}
void saveOutput(HWND w){
    wchar_t path[MAX_PATH]=L"AJ159APEXControl-diagnostico.txt";OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=w;of.lpstrFilter=L"Texto (*.txt)\0*.txt\0\0";of.lpstrFile=path;of.nMaxFile=MAX_PATH;of.lpstrDefExt=L"txt";of.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetSaveFileNameW(&of))return;const int n=GetWindowTextLengthW(output);std::wstring t(static_cast<std::size_t>(n)+1,L'\0');GetWindowTextW(output,t.data(),n+1);t.resize(n);const auto utf8=aj159apexcontrol::utf8(t);
    HANDLE h=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);DWORD written=0;bool ok=false;if(h!=INVALID_HANDLE_VALUE){ok=WriteFile(h,utf8.data(),static_cast<DWORD>(utf8.size()),&written,nullptr)&&written==utf8.size();CloseHandle(h);}MessageBoxW(w,ok?L"Diagnóstico guardado.":L"No se pudo guardar el diagnóstico.",L"AJ159APEXControl",MB_OK|(ok?MB_ICONINFORMATION:MB_ICONERROR));
}

void show(const std::wstring& s){SetWindowTextW(output,s.c_str());}
void write(const std::wstring& s){HANDLE h=GetStdHandle(STD_OUTPUT_HANDLE);if(!h||h==INVALID_HANDLE_VALUE){if(!AttachConsole(ATTACH_PARENT_PROCESS))return;h=GetStdHandle(STD_OUTPUT_HANDLE);}if(!h||h==INVALID_HANDLE_VALUE)return;std::wstring line=s+L"\r\n";DWORD mode=0,n=0;if(GetConsoleMode(h,&mode)){WriteConsoleW(h,line.data(),static_cast<DWORD>(line.size()),&n,nullptr);return;}const auto b=aj159apexcontrol::utf8(line);if(!b.empty())WriteFile(h,b.data(),static_cast<DWORD>(b.size()),&n,nullptr);}
HWND control(HWND parent,LPCWSTR type,LPCWSTR text,DWORD style,int x,int y,int w,int h,int id=0,DWORD ex=0){HWND c=CreateWindowExW(ex,type,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);if(c)SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);return c;}
void selectRate(int hz) {
    const auto count=SendMessageW(combo,CB_GETCOUNT,0,0);
    const auto text=std::to_wstring(hz);
    const auto index=hz>0?SendMessageW(combo,CB_FINDSTRINGEXACT,static_cast<WPARAM>(-1),reinterpret_cast<LPARAM>(text.c_str())):CB_ERR;
    SendMessageW(combo,CB_SETCURSEL,index>=0&&index<count?static_cast<WPARAM>(index):static_cast<WPARAM>(-1),0);
}
void perform(const wchar_t* cmd,int hz=0) {
    show(L"Operando... (mueve el mouse si está suspendido)");
    UpdateWindow(output);
    HCURSOR old=SetCursor(LoadCursorW(nullptr,IDC_WAIT));
    const std::wstring_view command(cmd);
    const bool readsBattery=command==L"--device-info"||command==L"--status"||command==L"--diagnostic"||command==L"--diagnostic-all";
    try {
        int observedRate=0;
        std::optional<unsigned> observedBattery;
        auto result=aj159apexcontrol::execute(cmd,hz,selectedMode(),&observedRate,readsBattery?&observedBattery:nullptr);
        if(readsBattery)showBattery(observedBattery);
        if(observedRate)selectRate(observedRate);
        // Only diagnostics containing raw blocks need the comparison parser.
        if(result.find(L"00: ")!=std::wstring::npos) {
            auto captures=parseCaptures(result);
            if(!captures.empty()) {
                const std::wstring key=std::wstring(cmd)+std::to_wstring(static_cast<int>(selectedMode()));
                const auto it=previous.find(key);
                lastDiff=it==previous.end()?L"Primera captura de este tipo. Repite la lectura para comparar.":diff(it->second,captures);
                previous[key]=std::move(captures);
            }
        }
        show(result);
    } catch(const std::exception& e) {
        if(readsBattery)showBattery(std::nullopt);
        if(std::wstring_view(cmd)==L"--get-rate"||std::wstring_view(cmd)==L"--set-rate")selectRate(0);
        show(L"ERROR: "+widen(e.what()));
    }
    SetCursor(old);
}
// One attempt per GUI launch, independent of the selected mouse transport.
// The scheduled --auto-clock path retains its existing bounded retry policy.
void syncGuiClock(bool manual){
    SetWindowTextW(clockStatus,L"Reloj: sincronizando...");
    UpdateWindow(clockStatus);
    try{
        const auto result=aj159apexcontrol::execute(L"--sync-clock");
        SetWindowTextW(clockStatus,(L"Reloj: "+result).c_str());
        if(manual)show(result);
    }catch(const std::exception& e){
        SetWindowTextW(clockStatus,L"Reloj: no sincronizado. Comprueba la base.");
        if(manual)show(L"ERROR: "+widen(e.what()));
    }
}
void layoutDiagnostics(HWND w,bool open){
    diagnosticsOpen=open;
    for(int id:{DiagnosticGroup,TransportLabel,ModeBox,List,Inspect,D3,Dpi,Buttons,Profile,All,Compare,Save,DeviceInfo})ShowWindow(GetDlgItem(w,id),open?SW_SHOW:SW_HIDE);
    SetDlgItemTextW(w,ToggleDiagnostics,open?L"Ocultar diagnóstico y pruebas":L"Diagnóstico y pruebas…");
    SetWindowPos(GetDlgItem(w,OutputLabel),nullptr,open?636:26,open?270:452,open?452:558,18,SWP_NOZORDER|SWP_NOACTIVATE);
    SetWindowPos(output,nullptr,open?636:26,open?292:472,open?452:558,open?216:66,SWP_NOZORDER|SWP_NOACTIVATE);
    RECT r{0,0,open?ExpandedWidth:CompactWidth,ClientHeight};
    AdjustWindowRect(&r,static_cast<DWORD>(GetWindowLongPtrW(w,GWL_STYLE)),FALSE);
    RECT now{};GetWindowRect(w,&now);MONITORINFO mi{};mi.cbSize=sizeof(mi);
    LONG x=now.left,y=now.top;
    if(GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&mi)){
        x=std::max(mi.rcWork.left,std::min(x,mi.rcWork.right-(r.right-r.left)));
        y=std::max(mi.rcWork.top,std::min(y,mi.rcWork.bottom-(r.bottom-r.top)));
    }
    SetWindowPos(w,nullptr,static_cast<int>(x),static_cast<int>(y),r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);
}
LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM wp,LPARAM lp){switch(m){case WM_CREATE:{
    control(w,L"STATIC",L"AJ159 APEX | v" AJ_VERSION_WIDE,0,16,14,165,22,HeaderLabel);
    batteryLabel=control(w,L"STATIC",L"Batería: —",SS_LEFT,183,14,96,22);
    dpiLabel=control(w,L"STATIC",L"DPI: —",SS_LEFT,281,14,146,22);
    lodLabel=control(w,L"STATIC",L"LOD: —",SS_LEFT,429,14,83,22);
    ShowWindow(batteryLabel,SW_HIDE);
    control(w,L"BUTTON",L"Actualizar",WS_TABSTOP,518,10,76,28,RefreshButton);
    connection=control(w,L"STATIC",L"Detectando...",0,16,42,578,22);
    control(w,L"BUTTON",L"Configuración del mouse",BS_GROUPBOX,12,70,586,190);
    control(w,L"STATIC",L"Frecuencia de sondeo (Hz)",0,26,94,558,20,RateLabel);
    combo=control(w,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,26,116,400,210,Rate);
    control(w,L"BUTTON",L"Aplicar",WS_TABSTOP,434,115,150,28,Apply);
    control(w,L"BUTTON",L"General y perfiles",WS_TABSTOP,26,151,558,30,GeneralEditor);
    control(w,L"BUTTON",L"DPI y colores",WS_TABSTOP,26,185,558,30,DpiEditor);
    control(w,L"BUTTON",L"Editar botones",WS_TABSTOP,26,219,272,30,ButtonEditor);
    control(w,L"BUTTON",L"Macros internas",WS_TABSTOP,306,219,278,30,MacroEditor);
    control(w,L"BUTTON",L"Base TFT y reloj",BS_GROUPBOX,12,270,586,132);
    clockStatus=control(w,L"STATIC",L"Reloj: pendiente de sincronización",0,26,292,558,22);
    control(w,L"BUTTON",L"Sincronizar ahora",WS_TABSTOP,26,320,180,28,Sync);
    control(w,L"BUTTON",L"Información TFT",WS_TABSTOP,214,320,180,28,TftInfo);
    control(w,L"BUTTON",L"Personalizar TFT",WS_TABSTOP,402,320,182,28,TftEditor);
    control(w,L"BUTTON",L"Activar reloj automático",WS_TABSTOP,26,356,180,32,Enable);
    control(w,L"BUTTON",L"Desactivar reloj automático",WS_TABSTOP,214,356,180,32,Disable);
    control(w,L"BUTTON",L"Cuenta regresiva",WS_TABSTOP,402,356,182,32,CountdownEditor);
    control(w,L"BUTTON",L"Restaurar configuración de fábrica",WS_TABSTOP,16,412,285,32,FactoryReset);
    control(w,L"BUTTON",L"Diagnóstico y pruebas…",WS_TABSTOP,309,412,285,32,ToggleDiagnostics);
    control(w,L"BUTTON",L"Diagnóstico y pruebas",BS_GROUPBOX,622,70,480,454,DiagnosticGroup);
    control(w,L"STATIC",L"Transporte (avanzado)",0,636,98,190,20,TransportLabel);
    modeBox=control(w,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,828,94,260,180,ModeBox);
    for(const auto* text:{L"Automático",L"2.4 GHz",L"USB cableado",L"Bluetooth LE"})SendMessageW(modeBox,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text));
    SendMessageW(modeBox,CB_SETCURSEL,0,0);
    control(w,L"BUTTON",L"Interfaces HID",WS_TABSTOP,636,130,145,28,List);
    control(w,L"BUTTON",L"Estado y D3",WS_TABSTOP,789,130,145,28,Inspect);
    control(w,L"BUTTON",L"Leer D3",WS_TABSTOP,942,130,146,28,D3);
    control(w,L"BUTTON",L"DPI (D4)",WS_TABSTOP,636,164,145,28,Dpi);
    control(w,L"BUTTON",L"Botones (D0)",WS_TABSTOP,789,164,145,28,Buttons);
    control(w,L"BUTTON",L"Perfil activo",WS_TABSTOP,942,164,146,28,Profile);
    control(w,L"BUTTON",L"Diagnóstico completo",WS_TABSTOP,636,198,145,28,All);
    control(w,L"BUTTON",L"Comparar anterior",WS_TABSTOP,789,198,145,28,Compare);
    control(w,L"BUTTON",L"Guardar TXT",WS_TABSTOP,942,198,146,28,Save);
    control(w,L"BUTTON",L"Estado e información del equipo",WS_TABSTOP,636,232,452,28,DeviceInfo);
    control(w,L"STATIC",L"Resultados de operaciones y diagnóstico",0,26,452,558,18,OutputLabel);
    output=control(w,L"EDIT",L"Listo. Cierra el configurador oficial antes de operar.\r\nNo se modifica firmware. TFT y macros experimentales.",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,26,472,558,66,Output,WS_EX_CLIENTEDGE);
    control(w,L"STATIC",L"By Abel Ledo  |  Spectrum Engineer Technologies",0,16,547,458,22);
    control(w,L"BUTTON",L"Créditos",WS_TABSTOP,488,540,106,28,Credits);
    layoutDiagnostics(w,false);
    SendMessageW(output,EM_SETLIMITTEXT,1024*1024,0);SendMessageW(output,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)),TRUE);
    DEV_BROADCAST_DEVICEINTERFACE_W filter{};filter.dbcc_size=sizeof(filter);filter.dbcc_devicetype=DBT_DEVTYP_DEVICEINTERFACE;HidD_GetHidGuid(&filter.dbcc_classguid);
    notifications=RegisterDeviceNotificationW(w,&filter,DEVICE_NOTIFY_WINDOW_HANDLE);
    PostMessageW(w,Startup,0,0);return 0;}
case Startup:{
    syncGuiClock(false);
    MSG pending{};while(PeekMessageW(&pending,w,Refresh,Refresh,PM_REMOVE)){}
    refreshDevices(w,true);return 0;}
case WM_DEVICECHANGE:if(wp==DBT_DEVICEARRIVAL||wp==DBT_DEVICEREMOVECOMPLETE||wp==DBT_DEVNODES_CHANGED)PostMessageW(w,Refresh,0,0);break;
case WM_ACTIVATE:if(LOWORD(wp)!=WA_INACTIVE&&output)PostMessageW(w,Refresh,0,0);break;
case Refresh:{MSG pending{};while(PeekMessageW(&pending,w,Refresh,Refresh,PM_REMOVE)){}if(IsWindowEnabled(w))refreshDevices(w,true);return 0;}
case WM_COMMAND:
    if(LOWORD(wp)==ModeBox&&HIWORD(wp)==CBN_SELCHANGE){refreshDevices(w,true);return 0;}
    if(HIWORD(wp)!=BN_CLICKED)break;
    {const int id=LOWORD(wp);
    if(id==Credits){
        MessageBoxW(w,L"AJ159APEXControl v" AJ_VERSION_WIDE L" (x64)\n\n"
                     L"Abel Elias Ledo Amachi\n"
                     L"Spectrum Engineer Technologies\n"
                     L"a.ledo.amachi@gmail.com\n\n"
                     L"Configurador independiente para AJAZZ AJ159 APEX.\n"
                     L"C++17 / Win32 nativo.",
                     L"Cr\u00e9ditos - AJ159APEXControl",MB_OK|MB_ICONINFORMATION);
        return 0;
    }
    if(id==ToggleDiagnostics){layoutDiagnostics(w,!diagnosticsOpen);return 0;}
    if(id==RefreshButton){refreshDevices(w,true);return 0;}
    if(id==TftEditor){aj159apexcontrol::openTftEditor(w);PostMessageW(w,Refresh,0,0);return 0;}
    if(id==TftInfo){try{const auto info=aj159apexcontrol::execute(L"--tft-info");show(info);MessageBoxW(w,info.c_str(),L"Información TFT (experimental)",MB_OK|MB_ICONINFORMATION);}catch(const std::exception& e){const auto msg=L"ERROR: "+widen(e.what());show(msg);MessageBoxW(w,msg.c_str(),L"Información TFT",MB_OK|MB_ICONWARNING);}return 0;}
    if(id!=List&&id!=Save&&id!=Compare&&id!=Enable&&id!=Disable&&id!=Sync){
        const bool unchanged=refreshDevices(w);
        if(!active||!IsWindowEnabled(GetDlgItem(w,id))){show(L"Transporte no disponible. Mueve el mouse y reintenta.");return 0;}
        if(!unchanged&&id==Apply){show(L"El transporte cambió. Selecciona nuevamente la frecuencia.");return 0;}
    }}
    switch(LOWORD(wp)){
    case MacroEditor:aj159apexcontrol::openMacroEditor(w,selectedMode());PostMessageW(w,Refresh,0,0);return 0;
    case CountdownEditor:aj159apexcontrol::openCountdownEditor(w,selectedMode());PostMessageW(w,Refresh,0,0);return 0;
    case GeneralEditor:aj159apexcontrol::openEditor(w,selectedMode(),aj159apexcontrol::Editor::General);PostMessageW(w,Refresh,0,0);return 0;
    case DpiEditor:aj159apexcontrol::openEditor(w,selectedMode(),aj159apexcontrol::Editor::Dpi);PostMessageW(w,Refresh,0,0);return 0;
    case ButtonEditor:aj159apexcontrol::openEditor(w,selectedMode(),aj159apexcontrol::Editor::Buttons);PostMessageW(w,Refresh,0,0);return 0;
    case FactoryReset:{
        const auto mode=selectedMode();
        const wchar_t* transport=aj159apexcontrol::modeName(mode);
        const std::wstring prompt=std::wstring(L"Transporte: ")+transport+L"\n\nSe perderán los ajustes personalizados del mouse y de sus ocho perfiles. En nuestras pruebas anteriores se conservaron los datos de la pantalla de la base.\n\n¿Restaurar configuración de fábrica?";
        if(MessageBoxW(w,prompt.c_str(),L"Confirmar restauración de fábrica",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return 0;
        const bool auditMacros=mode!=aj159apexcontrol::Mode::Bluetooth&&MessageBoxW(w,L"¿Comparar los 20 slots de macros antes y después del reset? Requiere muchas lecturas HID y puede tardar varios minutos. Si falla la lectura previa no se ejecuta el reset.",L"Auditoría de macros",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)==IDYES;
        SendMessageW(combo,CB_SETCURSEL,static_cast<WPARAM>(-1),0);
        previous.clear();lastDiff=L"Capturas anteriores descartadas tras solicitar la restauración.";
        show(L"Restaurando y verificando los ocho perfiles. No desconectes el mouse.");UpdateWindow(output);
        const auto old=SetCursor(LoadCursorW(nullptr,IDC_WAIT));
        try{show(aj159apexcontrol::restoreFactory(mode,auditMacros));if(aj159apexcontrol::supportsRate(mode))selectRate(1000);PostMessageW(w,Refresh,0,0);}
        catch(const std::exception& e){show(L"ERROR: "+widen(e.what()));}
        SetCursor(old);return 0;
    }
    case DeviceInfo:perform(L"--device-info");return 0;
    case Apply:{auto i=SendMessageW(combo,CB_GETCURSEL,0,0);if(i<0){show(L"Selecciona primero una frecuencia.");return 0;}if(static_cast<std::size_t>(i)<aj159apexcontrol::Rates.size())perform(L"--set-rate",aj159apexcontrol::Rates[static_cast<std::size_t>(i)]);return 0;}
    case Sync:syncGuiClock(true);return 0;case List:perform(L"--list");return 0;case Inspect:perform(L"--diagnostic");return 0;
    case Enable:perform(L"--enable-clock-task");return 0;
    case D3:perform(L"--get-d3");return 0;case Dpi:perform(L"--get-dpi");return 0;case Buttons:perform(L"--get-buttons");return 0;case Profile:perform(L"--get-profile");return 0;case All:perform(L"--diagnostic-all");return 0;case Save:saveOutput(w);return 0;case Compare:show(lastDiff);return 0;
    case Disable:perform(L"--disable-clock-task");return 0;}break;
case WM_DESTROY:if(notifications)UnregisterDeviceNotification(notifications);PostQuitMessage(0);return 0;}return DefWindowProcW(w,m,wp,lp);}
int gui(HINSTANCE instance,int showCmd){INITCOMMONCONTROLSEX controls{sizeof(INITCOMMONCONTROLSEX),ICC_BAR_CLASSES|ICC_STANDARD_CLASSES|ICC_HOTKEY_CLASS};if(!InitCommonControlsEx(&controls))return 1;WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=wnd;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(IDI_APP_ICON));wc.hIconSm=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(IDI_APP_ICON),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED));wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_BTNFACE+1);wc.lpszClassName=L"AJ159APEXControlWindow";if(!RegisterClassExW(&wc))return 1;DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT r{0,0,CompactWidth,ClientHeight};AdjustWindowRect(&r,style,FALSE);HWND w=CreateWindowW(wc.lpszClassName,L"AJ159APEXControl - AJ159 APEX",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);if(!w)return 1;aj159apexcontrol::WindowFonts fonts;fonts.apply(w,GetDlgItem(w,HeaderLabel),output);aj159apexcontrol::preferRoundedCorners(w);ShowWindow(w,showCmd);MSG msg{};BOOL rc;while((rc=GetMessageW(&msg,nullptr,0,0))>0){if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}if(IsWindow(w))DestroyWindow(w);return rc==-1?1:static_cast<int>(msg.wParam);}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int showCmd){
    int argc=0;LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(!argv)return 1;int result=0;
    try{if(argc==1){result=gui(instance,showCmd);LocalFree(argv);return result;}
        int pos=1;auto mode=Mode::Receiver;bool automatic=true;std::wstring cmd=argv[pos++];
        if(cmd==L"--usb"||cmd==L"--bluetooth"||cmd==L"--receiver"){automatic=false;mode=cmd==L"--usb"?Mode::Cable:cmd==L"--bluetooth"?Mode::Bluetooth:Mode::Receiver;if(pos>=argc)throw std::runtime_error("Falta comando.");cmd=argv[pos++];}
        if(cmd==L"--auto-clock"&&pos==argc){LocalFree(argv);return aj159apexcontrol::autoClock();}
        int hz=0;const bool numeric=cmd==L"--set-rate"||cmd==L"--set-debounce"||cmd==L"--set-profile"||cmd==L"--set-dpi1";
        if(numeric){if(pos+1!=argc)throw std::runtime_error("Falta valor numérico.");wchar_t* end=nullptr;long n=wcstol(argv[pos],&end,10);if(end==argv[pos]||*end||n<1||n>65535)throw std::runtime_error("Valor inválido.");hz=static_cast<int>(n);}else if(pos!=argc)throw std::runtime_error("Argumentos inválidos.");
        if(cmd==L"--version")write(L"AJ159APEXControl " AJ_VERSION_WIDE L" (x64)");else if(cmd==L"--help")write(L"AJ159APEXControl [--receiver | --usb | --bluetooth] comando: --sync-clock | --tft-info | --get-rate | --set-rate Hz | --list | --status | --get-d3 | --get-dpi | --get-buttons | --get-profile | --diagnostic-all | --set-debounce ms | --set-profile 1-8 | --set-dpi1 DPI | --mute-forward | --restore-forward | --firmware | --identity | --device-info | --version | --enable-clock-task | --disable-clock-task");else {if(automatic&&cmd!=L"--tft-info"&&cmd!=L"--sync-clock"&&cmd!=L"--list"&&cmd!=L"--enable-clock-task"&&cmd!=L"--disable-clock-task"){
            const auto devices=aj159apexcontrol::detectDevices();if(!devices.active)throw std::runtime_error("Sin transporte activo unico; especifica --receiver, --usb o --bluetooth.");mode=*devices.active;}
            write(aj159apexcontrol::execute(cmd,hz,mode));}
    }catch(const std::exception& e){write(L"ERROR: "+widen(e.what()));result=1;}LocalFree(argv);return result;
}
