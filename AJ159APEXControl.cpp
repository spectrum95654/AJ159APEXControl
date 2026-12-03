#include "App.h"
#include "Protocol.h"
#include "Settings.h"
#include <windows.h>
#include <shellapi.h>
#include <commdlg.h>
#include <map>
#include <array>
#include <sstream>
#include <iomanip>
#include <string>
#include <algorithm>
#include <cwchar>
#include <exception>
namespace {
constexpr int Read=101, Apply=102, Sync=103, Inspect=104, List=105, Enable=106, Disable=107, Rate=108, Output=109, Status=110, Dpi=111, Buttons=112, Profile=113, All=114, Save=115, Compare=116, D3=117, ModeBox=118, Firmware=124, GeneralEditor=126, DpiEditor=127, ButtonEditor=128, FactoryReset=129;
HWND combo=nullptr,output=nullptr,modeBox=nullptr;
aj159apexcontrol::Mode selectedMode(){auto n=SendMessageW(modeBox,CB_GETCURSEL,0,0);return n==1?aj159apexcontrol::Mode::Cable:n==2?aj159apexcontrol::Mode::Bluetooth:aj159apexcontrol::Mode::Receiver;}
std::map<std::wstring,std::wstring> previous;
std::wstring lastDiff=L"Realiza dos lecturas del mismo tipo para comparar.";
using Captures=std::map<std::wstring,std::array<unsigned,64>>;
Captures parseCaptures(const std::wstring& text){
    Captures result;std::wistringstream in(text);std::wstring line,label;std::array<unsigned,64> b{};unsigned rows=0;
    while(std::getline(in,line)){
        if(!line.empty()&&line.back()==L'\r')line.pop_back();
        if(line.size()>3 && line.substr(2,2)==L" ("){label=line.substr(0,2);rows=0;continue;}
        if(label.empty()||line.size()<4||line[2]!=L':')continue;
        std::wistringstream data(line);unsigned offset=0,v=0;wchar_t colon=0;
        if(!(data>>std::hex>>offset>>colon)||colon!=L':'||offset!=rows*16||rows>=4){label.clear();continue;}
        bool ok=true;for(unsigned i=0;i<16;++i){if(!(data>>v)||v>255){ok=false;break;}b[offset+i]=v;}
        if(!ok){label.clear();continue;}if(++rows==4){result[label]=b;label.clear();}
    }return result;
}
std::wstring diff(const std::wstring& old,const std::wstring& now){
    const auto a=parseCaptures(old),b=parseCaptures(now);std::wostringstream s;s<<L"Comparacion con la lectura anterior del mismo tipo:\r\n"<<std::uppercase<<std::hex<<std::setfill(L'0');
    bool matched=false;for(const auto& item:b){auto it=a.find(item.first);if(it==a.end())continue;matched=true;s<<item.first<<L":\r\n";bool changed=false;for(unsigned i=0;i<64;++i)if(it->second[i]!=item.second[i]){changed=true;s<<L"  0x"<<std::setw(2)<<i<<L": "<<std::setw(2)<<it->second[i]<<L" -> "<<std::setw(2)<<item.second[i]<<L"\r\n";}if(!changed)s<<L"  Sin cambios.\r\n";}if(!matched)s<<L"No hay bloques comunes.\r\n";return s.str();
}
void saveOutput(HWND w){
    wchar_t path[MAX_PATH]=L"AJ159APEXControl-diagnostico.txt";OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=w;of.lpstrFilter=L"Texto (*.txt)\0*.txt\0\0";of.lpstrFile=path;of.nMaxFile=MAX_PATH;of.lpstrDefExt=L"txt";of.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetSaveFileNameW(&of))return;const int n=GetWindowTextLengthW(output);std::wstring t(static_cast<std::size_t>(n)+1,L'\0');GetWindowTextW(output,t.data(),n+1);t.resize(n);const int bytes=WideCharToMultiByte(CP_UTF8,0,t.data(),n,nullptr,0,nullptr,nullptr);std::string utf8(static_cast<std::size_t>(bytes),'\0');if(bytes)WideCharToMultiByte(CP_UTF8,0,t.data(),n,utf8.data(),bytes,nullptr,nullptr);
    HANDLE h=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);DWORD written=0;bool ok=false;if(h!=INVALID_HANDLE_VALUE){ok=WriteFile(h,utf8.data(),static_cast<DWORD>(utf8.size()),&written,nullptr)&&written==utf8.size();CloseHandle(h);}MessageBoxW(w,ok?L"Diagnostico guardado.":L"No se pudo guardar el diagnostico.",L"AJ159APEXControl",MB_OK|(ok?MB_ICONINFORMATION:MB_ICONERROR));
}
std::wstring widen(const char* s){std::wstring w;while(*s)w+=static_cast<unsigned char>(*s++);return w;}
void show(const std::wstring& s){SetWindowTextW(output,s.c_str());}
void write(const std::wstring& s){HANDLE h=GetStdHandle(STD_OUTPUT_HANDLE);if(!h||h==INVALID_HANDLE_VALUE){if(!AttachConsole(ATTACH_PARENT_PROCESS))return;h=GetStdHandle(STD_OUTPUT_HANDLE);}if(!h||h==INVALID_HANDLE_VALUE)return;std::wstring line=s+L"\r\n";DWORD mode=0,n=0;if(GetConsoleMode(h,&mode)){WriteConsoleW(h,line.data(),static_cast<DWORD>(line.size()),&n,nullptr);return;}int len=WideCharToMultiByte(CP_UTF8,0,line.data(),static_cast<int>(line.size()),nullptr,0,nullptr,nullptr);if(len>0){std::string b(static_cast<std::size_t>(len),'\0');WideCharToMultiByte(CP_UTF8,0,line.data(),static_cast<int>(line.size()),b.data(),len,nullptr,nullptr);WriteFile(h,b.data(),static_cast<DWORD>(b.size()),&n,nullptr);}}
HWND control(HWND parent,LPCWSTR type,LPCWSTR text,DWORD style,int x,int y,int w,int h,int id=0,DWORD ex=0){HWND c=CreateWindowExW(ex,type,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);if(c)SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);return c;}
void perform(const wchar_t* cmd,int hz=0){show(L"Operando... (mueve el mouse si esta suspendido)");UpdateWindow(output);HCURSOR old=SetCursor(LoadCursorW(nullptr,IDC_WAIT));try{auto result=aj159apexcontrol::execute(cmd,hz,selectedMode());if(!parseCaptures(result).empty()){const std::wstring key=std::wstring(cmd)+std::to_wstring(static_cast<int>(selectedMode()));const auto it=previous.find(key);lastDiff=it==previous.end()?L"Primera captura de este tipo. Repite la lectura para comparar.":diff(it->second,result);previous[key]=result;}show(result);}catch(const std::exception& e){show(L"ERROR: "+widen(e.what()));}SetCursor(old);}
LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM wp,LPARAM lp){switch(m){case WM_CREATE:{
    control(w,L"STATIC",L"AJAZZ AJ159 APEX  |  AJ159APEXControl v0.1.4",0,16,14,500,25);
    control(w,L"STATIC",L"Frecuencia almacenada (Hz)",0,16,50,230,22);
    modeBox=control(w,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,340,42,156,150,ModeBox);
    for(const auto* text:{L"2.4 GHz",L"USB cableado",L"Bluetooth LE"})SendMessageW(modeBox,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text));SendMessageW(modeBox,CB_SETCURSEL,0,0);
    combo=control(w,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,16,74,128,210,Rate);
    for(int hz:aj159apexcontrol::Rates){auto t=std::to_wstring(hz);SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t.c_str()));}SendMessageW(combo,CB_SETCURSEL,static_cast<WPARAM>(-1),0);
    control(w,L"BUTTON",L"Leer frecuencia",WS_TABSTOP,155,73,130,28,Read);control(w,L"BUTTON",L"Aplicar",WS_TABSTOP,296,73,105,28,Apply);
    control(w,L"BUTTON",L"Sincronizar ahora",WS_TABSTOP,16,116,150,30,Sync);control(w,L"BUTTON",L"Activar reloj auto.",WS_TABSTOP,176,116,150,30,Enable);control(w,L"BUTTON",L"Desactivar reloj auto.",WS_TABSTOP,336,116,160,30,Disable);
    control(w,L"BUTTON",L"Interfaces HID (todas)",WS_TABSTOP,16,157,150,30,List);control(w,L"BUTTON",L"Estado / bateria",WS_TABSTOP,176,157,150,30,Status);control(w,L"BUTTON",L"Diagnostico D3",WS_TABSTOP,336,157,160,30,Inspect);
    control(w,L"BUTTON",L"Leer D3",WS_TABSTOP,16,197,112,30,D3);control(w,L"BUTTON",L"DPI (D4)",WS_TABSTOP,138,197,112,30,Dpi);control(w,L"BUTTON",L"Botones (D0)",WS_TABSTOP,260,197,112,30,Buttons);control(w,L"BUTTON",L"Perfil activo",WS_TABSTOP,382,197,114,30,Profile);
    control(w,L"BUTTON",L"Diagnostico completo",WS_TABSTOP,16,237,160,30,All);control(w,L"BUTTON",L"Comparar anterior",WS_TABSTOP,186,237,150,30,Compare);control(w,L"BUTTON",L"Guardar TXT",WS_TABSTOP,346,237,150,30,Save);
    control(w,L"STATIC",L"Configuracion (lee primero en cada editor)",0,16,280,480,22);
    control(w,L"BUTTON",L"General / perfiles",WS_TABSTOP,16,311,125,30,GeneralEditor);
    control(w,L"BUTTON",L"DPI y colores",WS_TABSTOP,151,311,112,30,DpiEditor);
    control(w,L"BUTTON",L"Editar botones",WS_TABSTOP,273,311,112,30,ButtonEditor);
    control(w,L"BUTTON",L"Firmware",WS_TABSTOP,395,311,101,30,Firmware);
    control(w,L"BUTTON",L"Restaurar configuracion de fabrica",WS_TABSTOP,16,350,480,30,FactoryReset);
    output=control(w,L"EDIT",L"Listo. Cierra el configurador oficial antes de operar.\r\nNo se modifica firmware ni imagenes.",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|ES_AUTOHSCROLL|WS_VSCROLL|WS_HSCROLL|WS_TABSTOP,16,390,480,260,Output,WS_EX_CLIENTEDGE);
    SendMessageW(output,EM_SETLIMITTEXT,1024*1024,0);SendMessageW(output,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)),TRUE);return 0;}
case WM_COMMAND: if(LOWORD(wp)==ModeBox&&HIWORD(wp)==CBN_SELCHANGE){SendMessageW(combo,CB_RESETCONTENT,0,0);auto mode=selectedMode();for(int hz:aj159apexcontrol::Rates){if(mode==aj159apexcontrol::Mode::Bluetooth||(mode==aj159apexcontrol::Mode::Cable&&hz>1000))break;auto t=std::to_wstring(hz);SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t.c_str()));}EnableWindow(combo,mode!=aj159apexcontrol::Mode::Bluetooth);EnableWindow(GetDlgItem(w,Apply),mode!=aj159apexcontrol::Mode::Bluetooth);show(L"Transporte seleccionado. Lee D3 antes de escribir.");return 0;}if(HIWORD(wp)!=BN_CLICKED)break;switch(LOWORD(wp)){
    case GeneralEditor:aj159apexcontrol::openEditor(w,selectedMode(),aj159apexcontrol::Editor::General);return 0;
    case DpiEditor:aj159apexcontrol::openEditor(w,selectedMode(),aj159apexcontrol::Editor::Dpi);return 0;
    case ButtonEditor:aj159apexcontrol::openEditor(w,selectedMode(),aj159apexcontrol::Editor::Buttons);return 0;
    case FactoryReset:{
        const auto mode=selectedMode();
        const wchar_t* transport=mode==aj159apexcontrol::Mode::Receiver?L"2.4 GHz":mode==aj159apexcontrol::Mode::Cable?L"USB cableado":L"Bluetooth LE";
        const std::wstring prompt=std::wstring(L"Transporte: ")+transport+L"\n\nSe perderan los ajustes personalizados del mouse y de sus ocho perfiles. La configuracion y los GIF de la base se conservaron en las pruebas del fabricante.\n\nRestaurar configuracion de fabrica?";
        if(MessageBoxW(w,prompt.c_str(),L"Confirmar restauracion de fabrica",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return 0;
        SendMessageW(combo,CB_SETCURSEL,static_cast<WPARAM>(-1),0);
        previous.clear();lastDiff=L"Capturas anteriores descartadas tras solicitar Reset.";
        show(L"Restaurando y verificando los ocho perfiles. No desconectes el mouse.");UpdateWindow(output);
        const auto old=SetCursor(LoadCursorW(nullptr,IDC_WAIT));
        try{show(aj159apexcontrol::restoreFactory(mode));if(mode!=aj159apexcontrol::Mode::Bluetooth)SendMessageW(combo,CB_SETCURSEL,3,0);}
        catch(const std::exception& e){show(L"ERROR: "+widen(e.what()));}
        SetCursor(old);return 0;
    }
    case Firmware:perform(L"--firmware");return 0;
    case Read:perform(L"--get-rate");return 0;
    case Apply:{auto i=SendMessageW(combo,CB_GETCURSEL,0,0);if(i<0){show(L"Selecciona primero una frecuencia.");return 0;}if(static_cast<std::size_t>(i)<aj159apexcontrol::Rates.size()&&MessageBoxW(w,L"Cambiar la frecuencia configurada? Se verificara el bloque D3 despues de escribir.",L"AJ159APEXControl",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES)perform(L"--set-rate",aj159apexcontrol::Rates[static_cast<std::size_t>(i)]);return 0;}
    case Sync:perform(L"--sync-clock");return 0;case List:perform(L"--list");return 0;case Inspect:perform(L"--diagnostic");return 0;case Status:perform(L"--status");return 0;
    case Enable:if(MessageBoxW(w,L"Guarda este EXE en una ruta fija. Desactiva antes la tarea AJAZZ antigua. Registrar sincronizacion automatica para esta cuenta?",L"AJ159APEXControl",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES)perform(L"--enable-clock-task");return 0;
    case D3:perform(L"--get-d3");return 0;case Dpi:perform(L"--get-dpi");return 0;case Buttons:perform(L"--get-buttons");return 0;case Profile:perform(L"--get-profile");return 0;case All:perform(L"--diagnostic-all");return 0;case Save:saveOutput(w);return 0;case Compare:show(lastDiff);return 0;
    case Disable:perform(L"--disable-clock-task");return 0;}break;
case WM_DESTROY:PostQuitMessage(0);return 0;}return DefWindowProcW(w,m,wp,lp);}
int gui(HINSTANCE instance,int showCmd){WNDCLASSW wc{};wc.lpfnWndProc=wnd;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_BTNFACE+1);wc.lpszClassName=L"AJ159APEXControlWindow";if(!RegisterClassW(&wc))return 1;DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT r{0,0,512,666};AdjustWindowRect(&r,style,FALSE);HWND w=CreateWindowW(wc.lpszClassName,L"AJ159APEXControl - AJ159 APEX",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);if(!w)return 1;ShowWindow(w,showCmd);MSG msg{};BOOL rc;while((rc=GetMessageW(&msg,nullptr,0,0))>0){if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}return rc==-1?1:static_cast<int>(msg.wParam);}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int showCmd){
    int argc=0;LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(!argv)return 1;int result=0;
    try{if(argc==1){result=gui(instance,showCmd);LocalFree(argv);return result;}
        int pos=1;auto mode=aj159apexcontrol::Mode::Receiver;std::wstring cmd=argv[pos++];
        if(cmd==L"--usb"||cmd==L"--bluetooth"){mode=cmd==L"--usb"?aj159apexcontrol::Mode::Cable:aj159apexcontrol::Mode::Bluetooth;if(pos>=argc)throw std::runtime_error("Falta comando.");cmd=argv[pos++];}
        if(cmd==L"--auto-clock"&&pos==argc){LocalFree(argv);return aj159apexcontrol::autoClock();}
        int hz=0;const bool numeric=cmd==L"--set-rate"||cmd==L"--set-debounce"||cmd==L"--set-profile"||cmd==L"--set-dpi1";
        if(numeric){if(pos+1!=argc)throw std::runtime_error("Falta valor numerico.");wchar_t* end=nullptr;long n=wcstol(argv[pos],&end,10);if(end==argv[pos]||*end||n<1||n>65535)throw std::runtime_error("Valor invalido.");hz=static_cast<int>(n);}else if(pos!=argc)throw std::runtime_error("Argumentos invalidos.");
        if(cmd==L"--help")write(L"AJ159APEXControl [--usb | --bluetooth] comando: --sync-clock | --get-rate | --set-rate Hz | --list | --status | --get-d3 | --get-dpi | --get-buttons | --get-profile | --diagnostic-all | --set-debounce ms | --set-profile 1-8 | --set-dpi1 DPI | --mute-forward | --restore-forward | --firmware | --enable-clock-task | --disable-clock-task");else write(aj159apexcontrol::execute(cmd,hz,mode));
    }catch(const std::exception& e){write(L"ERROR: "+widen(e.what()));result=1;}LocalFree(argv);return result;
}
