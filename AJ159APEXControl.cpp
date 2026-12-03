#include "App.h"
#include "Protocol.h"
#include <windows.h>
#include <shellapi.h>
#include <string>
#include <algorithm>
#include <cwchar>
#include <exception>
namespace {
constexpr int Read=101, Apply=102, Sync=103, Inspect=104, List=105, Enable=106, Disable=107, Rate=108, Output=109, Status=110;
HWND combo=nullptr,output=nullptr;
std::wstring widen(const char* s){std::wstring w;while(*s)w+=static_cast<unsigned char>(*s++);return w;}
void show(const std::wstring& s){SetWindowTextW(output,s.c_str());}
void write(const std::wstring& s){HANDLE h=GetStdHandle(STD_OUTPUT_HANDLE);if(!h||h==INVALID_HANDLE_VALUE){if(!AttachConsole(ATTACH_PARENT_PROCESS))return;h=GetStdHandle(STD_OUTPUT_HANDLE);}if(!h||h==INVALID_HANDLE_VALUE)return;std::wstring line=s+L"\r\n";DWORD mode=0,n=0;if(GetConsoleMode(h,&mode)){WriteConsoleW(h,line.data(),static_cast<DWORD>(line.size()),&n,nullptr);return;}int len=WideCharToMultiByte(CP_UTF8,0,line.data(),static_cast<int>(line.size()),nullptr,0,nullptr,nullptr);if(len>0){std::string b(static_cast<std::size_t>(len),'\0');WideCharToMultiByte(CP_UTF8,0,line.data(),static_cast<int>(line.size()),b.data(),len,nullptr,nullptr);WriteFile(h,b.data(),static_cast<DWORD>(b.size()),&n,nullptr);}}
HWND control(HWND parent,LPCWSTR type,LPCWSTR text,DWORD style,int x,int y,int w,int h,int id=0,DWORD ex=0){HWND c=CreateWindowExW(ex,type,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);if(c)SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);return c;}
void perform(const wchar_t* cmd,int hz=0){show(L"Operando... (mueve el mouse si esta suspendido)");UpdateWindow(output);HCURSOR old=SetCursor(LoadCursorW(nullptr,IDC_WAIT));try{show(aj159apexcontrol::execute(cmd,hz));}catch(const std::exception& e){show(L"ERROR: "+widen(e.what()));}SetCursor(old);}
LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM wp,LPARAM lp){switch(m){case WM_CREATE:{
    control(w,L"STATIC",L"AJAZZ AJ159 APEX  |  AJ159APEXControl v0.1.0",0,16,14,500,25);
    control(w,L"STATIC",L"Frecuencia configurada (Hz)",0,16,50,230,22);
    combo=control(w,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,16,74,128,210,Rate);
    for(int hz:aj159apexcontrol::Rates){auto t=std::to_wstring(hz);SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t.c_str()));}SendMessageW(combo,CB_SETCURSEL,static_cast<WPARAM>(-1),0);
    control(w,L"BUTTON",L"Leer frecuencia",WS_TABSTOP,155,73,130,28,Read);control(w,L"BUTTON",L"Aplicar",WS_TABSTOP,296,73,105,28,Apply);
    control(w,L"BUTTON",L"Sincronizar ahora",WS_TABSTOP,16,116,150,30,Sync);control(w,L"BUTTON",L"Activar reloj auto.",WS_TABSTOP,176,116,150,30,Enable);control(w,L"BUTTON",L"Desactivar reloj auto.",WS_TABSTOP,336,116,160,30,Disable);
    control(w,L"BUTTON",L"Interfaces HID",WS_TABSTOP,16,157,150,30,List);control(w,L"BUTTON",L"Estado F7",WS_TABSTOP,176,157,150,30,Status);control(w,L"BUTTON",L"Diagnostico D3 + F7",WS_TABSTOP,336,157,160,30,Inspect);
    output=control(w,L"EDIT",L"Listo. Cierra el configurador oficial antes de operar.\r\nNo se modifica firmware ni imagenes.",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|ES_AUTOHSCROLL|WS_VSCROLL|WS_HSCROLL|WS_TABSTOP,16,200,480,224,Output,WS_EX_CLIENTEDGE);
    SendMessageW(output,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)),TRUE);return 0;}
case WM_COMMAND: if(HIWORD(wp)!=BN_CLICKED)break;switch(LOWORD(wp)){
    case Read:perform(L"--get-rate");return 0;
    case Apply:{auto i=SendMessageW(combo,CB_GETCURSEL,0,0);if(i<0){show(L"Selecciona primero una frecuencia.");return 0;}if(static_cast<std::size_t>(i)<aj159apexcontrol::Rates.size()&&MessageBoxW(w,L"Cambiar la frecuencia configurada? Se verificara el bloque D3 despues de escribir.",L"AJ159APEXControl",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES)perform(L"--set-rate",aj159apexcontrol::Rates[static_cast<std::size_t>(i)]);return 0;}
    case Sync:perform(L"--sync-clock");return 0;case List:perform(L"--list");return 0;case Inspect:perform(L"--diagnostic");return 0;case Status:perform(L"--status");return 0;
    case Enable:if(MessageBoxW(w,L"Guarda este EXE en una ruta fija. Desactiva antes la tarea AJAZZ antigua. Registrar sincronizacion automatica para esta cuenta?",L"AJ159APEXControl",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES)perform(L"--enable-clock-task");return 0;
    case Disable:perform(L"--disable-clock-task");return 0;}break;
case WM_DESTROY:PostQuitMessage(0);return 0;}return DefWindowProcW(w,m,wp,lp);}
int gui(HINSTANCE instance,int showCmd){WNDCLASSW wc{};wc.lpfnWndProc=wnd;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_BTNFACE+1);wc.lpszClassName=L"AJ159APEXControlWindow";if(!RegisterClassW(&wc))return 1;DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT r{0,0,512,440};AdjustWindowRect(&r,style,FALSE);HWND w=CreateWindowW(wc.lpszClassName,L"AJ159APEXControl - AJ159 APEX",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);if(!w)return 1;ShowWindow(w,showCmd);MSG msg{};BOOL rc;while((rc=GetMessageW(&msg,nullptr,0,0))>0){if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}return rc==-1?1:static_cast<int>(msg.wParam);}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int showCmd){int argc=0;LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(!argv)return 1;int result=0;try{if(argc==1){result=gui(instance,showCmd);LocalFree(argv);return result;}std::wstring cmd=argv[1];if(cmd==L"--auto-clock"&&argc==2){LocalFree(argv);return aj159apexcontrol::autoClock();}int hz=0;if(cmd==L"--set-rate"&&argc==3){wchar_t* end=nullptr;long n=wcstol(argv[2],&end,10);if(!end||*end||std::find(aj159apexcontrol::Rates.begin(),aj159apexcontrol::Rates.end(),n)==aj159apexcontrol::Rates.end())throw std::runtime_error("Frecuencia no admitida.");hz=static_cast<int>(n);}else if(argc!=2||cmd==L"--set-rate")throw std::runtime_error("Argumentos invalidos.");if(cmd==L"--help")write(L"AJ159APEXControl: --sync-clock | --get-rate | --set-rate Hz | --list | --status | --diagnostic | --enable-clock-task | --disable-clock-task");else write(aj159apexcontrol::execute(cmd,hz));}catch(const std::exception& e){write(L"ERROR: "+widen(e.what()));result=1;}LocalFree(argv);return result;}
