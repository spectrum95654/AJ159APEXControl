#include "Version.h"
#include "Automation.h"
#include "Text.h"
#include "NativeUi.h"
#include <commctrl.h>
#include <windows.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <filesystem>
#include <stdexcept>
#include <string>
namespace fs=std::filesystem;
namespace {
constexpr wchar_t title[]=L"AJ159APEXControl - Instalador x64";
constexpr wchar_t exeName[]=L"AJ159APEXControl.exe";
constexpr wchar_t setupName[]=L"AJ159APEXControl_Setup.exe";
constexpr wchar_t uninstallKey[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\AJ159APEXControl";
constexpr int Install=101,Remove=102;
using Microsoft::WRL::ComPtr;
void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
void hrcheck(HRESULT hr,const char* msg){check(SUCCEEDED(hr),msg);}
fs::path known(REFKNOWNFOLDERID id){PWSTR p=nullptr;hrcheck(SHGetKnownFolderPath(id,KF_FLAG_DEFAULT,nullptr,&p),"No se pudo obtener carpeta de Windows.");fs::path path(p);CoTaskMemFree(p);return path;}
fs::path self(){std::wstring p(32768,L'\0');const auto n=GetModuleFileNameW(nullptr,p.data(),static_cast<DWORD>(p.size()));check(n&&n<p.size(),"No se pudo obtener ruta del instalador.");p.resize(n);return p;}
fs::path directory(){return known(FOLDERID_ProgramFiles)/L"AJ159APEXControl";}
fs::path shortcut(REFKNOWNFOLDERID folder){return known(folder)/L"AJ159APEXControl.lnk";}
void makeShortcut(const fs::path& app,REFKNOWNFOLDERID folder){ComPtr<IShellLinkW> link;hrcheck(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(link.GetAddressOf())),"Crear acceso directo.");hrcheck(link->SetPath(app.c_str()),"Ruta de acceso directo.");hrcheck(link->SetWorkingDirectory(app.parent_path().c_str()),"Carpeta de acceso directo.");ComPtr<IPersistFile> persist;hrcheck(link.As(&persist),"Guardar acceso directo.");hrcheck(persist->Save(shortcut(folder).c_str(),TRUE),"Guardar acceso directo.");}
void registerUninstall(const fs::path& setup,const std::wstring& owner){HKEY key=nullptr;check(RegCreateKeyExW(HKEY_LOCAL_MACHINE,uninstallKey,0,nullptr,0,KEY_SET_VALUE|KEY_WOW64_64KEY,nullptr,&key,nullptr)==ERROR_SUCCESS,"Registrar desinstalador.");
    auto set=[&](const wchar_t* name,const std::wstring& value){return RegSetValueExW(key,name,0,REG_SZ,reinterpret_cast<const BYTE*>(value.c_str()),static_cast<DWORD>((value.size()+1)*sizeof(wchar_t)))==ERROR_SUCCESS;};
    bool ok=set(L"DisplayName",L"AJ159APEXControl")&&set(L"DisplayVersion",AJ_VERSION_WIDE)&&set(L"Publisher",L"Spectrum Engineer Technologies")&&set(L"UninstallString",L"\""+setup.wstring()+L"\" --uninstall")&&set(L"DisplayIcon",(setup.parent_path()/exeName).wstring())&&set(L"InstallLocation",setup.parent_path().wstring())&&set(L"ClockUserSid",owner);
    DWORD one=1;ok=ok&&RegSetValueExW(key,L"NoModify",0,REG_DWORD,reinterpret_cast<const BYTE*>(&one),sizeof(one))==ERROR_SUCCESS;ok=ok&&RegSetValueExW(key,L"NoRepair",0,REG_DWORD,reinterpret_cast<const BYTE*>(&one),sizeof(one))==ERROR_SUCCESS;RegCloseKey(key);check(ok,"Registrar valores de desinstalación.");}
std::wstring registeredOwner(){
    wchar_t value[256]{};DWORD size=sizeof(value);
    const auto status=RegGetValueW(HKEY_LOCAL_MACHINE,uninstallKey,L"ClockUserSid",RRF_RT_REG_SZ|RRF_SUBKEY_WOW6464KEY,nullptr,value,&size);
    if(status==ERROR_FILE_NOT_FOUND||status==ERROR_PATH_NOT_FOUND)return {};
    check(status==ERROR_SUCCESS,"Leer cuenta de sincronización.");return value;
}
void install(){
    auto owner=registeredOwner();if(owner.empty())owner=aj159apexcontrol::interactiveUserSid();
    const auto dir=directory(),app=dir/exeName,setup=dir/setupName,tmp=dir/L"AJ159APEXControl.new";
    fs::create_directories(dir);
    HRSRC r=FindResourceW(nullptr,MAKEINTRESOURCEW(101),RT_RCDATA);check(r!=nullptr,"Instalador sin ejecutable integrado.");HGLOBAL data=LoadResource(nullptr,r);const auto size=SizeofResource(nullptr,r);const void* bytes=LockResource(data);check(bytes&&size,"Recurso de instalación inválido.");
    HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);check(h!=INVALID_HANDLE_VALUE,"Crear archivo de instalación.");DWORD n=0;const bool ok=WriteFile(h,bytes,size,&n,nullptr)&&n==size;CloseHandle(h);if(!ok){DeleteFileW(tmp.c_str());throw std::runtime_error("Escribir ejecutable.");}
    if(!MoveFileExW(tmp.c_str(),app.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){DeleteFileW(tmp.c_str());throw std::runtime_error("Cierra AJ159APEXControl y reintenta; no se reemplazó el ejecutable.");}
    if(self()!=setup)check(CopyFileW(self().c_str(),setup.c_str(),FALSE)!=0,"No se pudo copiar el instalador. Cierra otra instancia del instalador.");
    makeShortcut(app,FOLDERID_CommonPrograms);makeShortcut(app,FOLDERID_PublicDesktop);registerUninstall(setup,owner);aj159apexcontrol::enableClockTaskForUser(app.wstring(),owner);
}
void removeInstalled(){
    const auto dir=directory(),app=dir/exeName,setup=dir/setupName;
    const auto owner=registeredOwner();if(!owner.empty())aj159apexcontrol::disableClockTaskForUser(owner);
    // Do not terminate the mouse application during a possible HID write.
    if(fs::exists(app))check(DeleteFileW(app.c_str())!=0,"Cierra AJ159APEXControl y reintenta.");
    if(fs::exists(setup))check(DeleteFileW(setup.c_str())!=0,"No se pudo eliminar el instalador.");
    std::error_code ec;fs::remove(shortcut(FOLDERID_CommonPrograms),ec);check(!ec,"No se pudo eliminar el acceso directo del menú Inicio.");
    fs::remove(shortcut(FOLDERID_PublicDesktop),ec);check(!ec,"No se pudo eliminar el acceso directo del escritorio.");
    const auto e=RegDeleteTreeW(HKEY_LOCAL_MACHINE,uninstallKey);check(e==ERROR_SUCCESS||e==ERROR_FILE_NOT_FOUND,"No se pudo eliminar el registro de desinstalación.");
    fs::remove(dir,ec); // leave any user files untouched
}
bool same(const fs::path& a,const fs::path& b){return _wcsicmp(a.c_str(),b.c_str())==0;}
void uninstall(){
    if(same(self(),directory()/setupName)){
        // Keep the elevated helper in a protected Program Files directory,
        // never in a standard user's writable TEMP directory.
        GUID id{};hrcheck(CoCreateGuid(&id),"Crear identificador de desinstalación.");
        wchar_t suffix[40]{};check(StringFromGUID2(id,suffix,40)>0,"Crear nombre de desinstalación.");
        const auto helper=known(FOLDERID_ProgramFiles)/(std::wstring(L"AJ159APEXControl-Uninstall-")+suffix);
        check(CreateDirectoryW(helper.c_str(),nullptr)!=0,"Crear carpeta temporal protegida.");
        const auto exe=helper/setupName;
        if(!CopyFileW(self().c_str(),exe.c_str(),TRUE)){RemoveDirectoryW(helper.c_str());throw std::runtime_error("No se pudo copiar desinstalador temporal.");}
        // An inheritable process handle lets the child wait without a PID reuse race.
        HANDLE parent=nullptr;if(!DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),&parent,SYNCHRONIZE,TRUE,0)){DeleteFileW(exe.c_str());RemoveDirectoryW(helper.c_str());throw std::runtime_error("No se pudo preparar desinstalación.");}
        std::wstring cmd=L"\""+exe.wstring()+L"\" --remove-helper "+std::to_wstring(reinterpret_cast<UINT_PTR>(parent));STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
        const BOOL ok=CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi);CloseHandle(parent);if(!ok){DeleteFileW(exe.c_str());RemoveDirectoryW(helper.c_str());throw std::runtime_error("No se pudo ejecutar desinstalador temporal.");}CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return;
    }
    removeInstalled();MessageBoxW(nullptr,L"Desinstalación completada.",title,MB_OK|MB_ICONINFORMATION);
}
void report(const std::exception& e){MessageBoxW(nullptr,aj159apexcontrol::widen(e.what()).c_str(),L"AJ159APEXControl - Error",MB_OK|MB_ICONERROR);}
LRESULT CALLBACK window(HWND w,UINT m,WPARAM wp,LPARAM lp){switch(m){case WM_CREATE:
    CreateWindowW(L"STATIC",L"AJ159APEXControl v" AJ_VERSION_WIDE L" (x64)\r\nInstalación en Archivos de programa.\r\nBy Abel Ledo",WS_CHILD|WS_VISIBLE,16,15,330,50,w,nullptr,nullptr,nullptr);
    CreateWindowW(L"BUTTON",L"Instalar / actualizar",WS_CHILD|WS_VISIBLE|WS_TABSTOP,16,75,155,34,w,reinterpret_cast<HMENU>(static_cast<INT_PTR>(Install)),nullptr,nullptr);
    CreateWindowW(L"BUTTON",L"Desinstalar",WS_CHILD|WS_VISIBLE|WS_TABSTOP,180,75,155,34,w,reinterpret_cast<HMENU>(static_cast<INT_PTR>(Remove)),nullptr,nullptr);return 0;
case WM_COMMAND:if(HIWORD(wp)==BN_CLICKED){try{if(LOWORD(wp)==Install){install();MessageBoxW(w,(L"Instalación completada.\n\nRuta: "+directory().wstring()+L"\nAccesos directos: escritorio y menú Inicio.\nReloj automático habilitado para la cuenta registrada.").c_str(),title,MB_OK|MB_ICONINFORMATION);DestroyWindow(w);}else if(LOWORD(wp)==Remove&&MessageBoxW(w,L"¿Eliminar la aplicación y su tarea de reloj?",title,MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES){uninstall();DestroyWindow(w);}}catch(const std::exception& e){report(e);}return 0;}break;
case WM_DESTROY:PostQuitMessage(0);return 0;}return DefWindowProcW(w,m,wp,lp);}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR args,int show){
    const HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(FAILED(hr))return 1;int code=0;
    try{const std::wstring arg=args;const std::wstring prefix=L"--remove-helper ";if(arg.rfind(prefix,0)==0){const auto helper=self();const auto folder=helper.parent_path();check(same(helper.filename(),fs::path(setupName))&&same(folder.parent_path(),known(FOLDERID_ProgramFiles))&&folder.filename().wstring().rfind(L"AJ159APEXControl-Uninstall-",0)==0,"Ruta del desinstalador temporal no válida.");HANDLE parent=reinterpret_cast<HANDLE>(static_cast<UINT_PTR>(std::stoull(arg.substr(prefix.size()))));const auto wait=WaitForSingleObject(parent,30000);CloseHandle(parent);check(wait==WAIT_OBJECT_0,"El instalador sigue abierto.");removeInstalled();MessageBoxW(nullptr,L"Desinstalación completada.",title,MB_OK|MB_ICONINFORMATION);if(!MoveFileExW(self().c_str(),nullptr,MOVEFILE_DELAY_UNTIL_REBOOT)||!MoveFileExW(self().parent_path().c_str(),nullptr,MOVEFILE_DELAY_UNTIL_REBOOT)) MessageBoxW(nullptr,(L"No se pudo programar toda la limpieza temporal. Puedes eliminar esta carpeta al cerrar el instalador:\n"+self().parent_path().wstring()).c_str(),title,MB_OK|MB_ICONINFORMATION);}
        else if(arg==L"--uninstall"){if(MessageBoxW(nullptr,L"¿Eliminar la aplicación y su tarea de reloj?",title,MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES)uninstall();}
        else if(arg.empty()){INITCOMMONCONTROLSEX controls{sizeof(INITCOMMONCONTROLSEX),ICC_STANDARD_CLASSES};check(InitCommonControlsEx(&controls)!=0,"Inicializar controles de Windows.");WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=window;wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(100));wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_BTNFACE+1);wc.lpszClassName=L"AJ159APEXControlSetup";check(RegisterClassW(&wc)!=0,"Registrar ventana.");HWND w=CreateWindowW(wc.lpszClassName,title,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,370,170,nullptr,nullptr,instance,nullptr);check(w!=nullptr,"Crear ventana.");aj159apexcontrol::WindowFonts fonts;fonts.apply(w);aj159apexcontrol::preferRoundedCorners(w);ShowWindow(w,show);MSG msg{};BOOL rc;while((rc=GetMessageW(&msg,nullptr,0,0))>0){if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}if(IsWindow(w))DestroyWindow(w);if(rc<0)code=1;}
        else throw std::runtime_error("Argumento desconocido.");
    }catch(const std::exception& e){report(e);code=1;}CoUninitialize();return code;
}
