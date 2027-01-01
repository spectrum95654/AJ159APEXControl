#include "Automation.h"
#include <windows.h>
#include <taskschd.h>
#include <sddl.h>
#include <wrl/client.h>
#include <string>
#include <vector>
#include <stdexcept>
#include <cstdio>
#include <new>
namespace aj159apexcontrol {
namespace {
using Microsoft::WRL::ComPtr;
void check(HRESULT hr,const char* what){if(FAILED(hr)){char b[16]{}; std::snprintf(b,sizeof(b),"0x%08lX",static_cast<unsigned long>(hr)); throw std::runtime_error(std::string(what)+" ("+b+")");}}
struct Com { Com(){check(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED),"Inicializar COM");} ~Com(){CoUninitialize();} };
struct Bstr { BSTR v; explicit Bstr(const std::wstring& s):v(SysAllocString(s.c_str())){if(!v) throw std::bad_alloc();} ~Bstr(){SysFreeString(v);} Bstr(const Bstr&)=delete; Bstr& operator=(const Bstr&)=delete; };
struct Handle{HANDLE v=nullptr;~Handle(){if(v) CloseHandle(v);}};
struct LocalString{LPWSTR v=nullptr;~LocalString(){if(v) LocalFree(v);}};
std::wstring processSid(HANDLE process){Handle t; if(!OpenProcessToken(process,TOKEN_QUERY,&t.v)) throw std::runtime_error("No se pudo abrir el token."); DWORD n=0; GetTokenInformation(t.v,TokenUser,nullptr,0,&n); if(!n) throw std::runtime_error("No se pudo leer SID."); std::vector<unsigned char> b(n); if(!GetTokenInformation(t.v,TokenUser,b.data(),n,&n)) throw std::runtime_error("No se pudo leer usuario."); LocalString s; if(!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(b.data())->User.Sid,&s.v)) throw std::runtime_error("No se pudo convertir SID."); return s.v;}
std::wstring sid(){return processSid(GetCurrentProcess());}
void validateSid(const std::wstring& value){PSID raw=nullptr;if(!ConvertStringSidToSidW(value.c_str(),&raw))throw std::runtime_error("SID de usuario inválido.");LocalFree(raw);if(value.find_first_not_of(L"S-0123456789")!=std::wstring::npos)throw std::runtime_error("SID de usuario inválido.");}
std::wstring exePath(){std::wstring p(32768,L'\0'); DWORD n=GetModuleFileNameW(nullptr,p.data(),static_cast<DWORD>(p.size())); if(!n||n>=p.size()) throw std::runtime_error("No se pudo identificar AjazzControl.exe."); p.resize(n); return p;}
std::wstring xml(const std::wstring& s){std::wstring out; for(auto c:s){switch(c){case L'&':out+=L"&amp;";break;case L'<':out+=L"&lt;";break;case L'>':out+=L"&gt;";break;case L'\"':out+=L"&quot;";break;case L'\'':out+=L"&apos;";break;default:out+=c;}}return out;}
struct Scheduler { Com com; ComPtr<ITaskService> service; ComPtr<ITaskFolder> folder; std::wstring user,name;
    explicit Scheduler(const std::wstring& owner):user(owner),name(L"AjazzControl-Reloj-"+owner){validateSid(user);check(CoCreateInstance(CLSID_TaskScheduler,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(service.GetAddressOf())),"Abrir Programador de tareas"); VARIANT empty{}; check(service->Connect(empty,empty,empty,empty),"Conectar Programador"); Bstr root(L"\\");check(service->GetFolder(root.v,folder.GetAddressOf()),"Abrir carpeta de tareas");}
};
void checkLegacyTask(Scheduler& s){
    Bstr name(L"AJ159APEXControl-Reloj-"+s.user);ComPtr<IRegisteredTask> task;
    const auto hr=s.folder->GetTask(name.v,task.GetAddressOf());
    if(hr==HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND)||hr==HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND))return;
    check(hr,"Comprobar tarea de reloj anterior");VARIANT_BOOL enabled=VARIANT_FALSE;
    check(task->get_Enabled(&enabled),"Comprobar estado de tarea anterior");
    if(enabled==VARIANT_TRUE)throw std::runtime_error("Desinstala AJ159APEXControl o deshabilita su tarea de reloj antes de activar AjazzControl. No se duplicará la sincronización.");
}
}
void verifyNoLegacyClockTaskForUser(const std::wstring& owner){Scheduler s(owner);checkLegacyTask(s);}
std::wstring interactiveUserSid(){
    // An elevated installer may have been started with another account's credentials.
    // Resolve the desktop shell's user, not the elevated token's user.
    const HWND shell=GetShellWindow(); DWORD pid=0;
    if(!shell||!GetWindowThreadProcessId(shell,&pid)||!pid)throw std::runtime_error("No se pudo identificar la cuenta del escritorio. Ejecuta el instalador desde una sesión interactiva.");
    DWORD session=0,ownSession=0;
    if(!ProcessIdToSessionId(pid,&session)||!ProcessIdToSessionId(GetCurrentProcessId(),&ownSession)||session!=ownSession)throw std::runtime_error("No se pudo verificar la sesión del escritorio.");
    Handle process;process.v=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process.v)throw std::runtime_error("No se pudo identificar la cuenta del escritorio.");
    return processSid(process.v);
}
bool clockTaskRunningForUser(const std::wstring& owner){Scheduler s(owner);Bstr name(s.name);ComPtr<IRegisteredTask> task;
    const auto hr=s.folder->GetTask(name.v,task.GetAddressOf());if(hr==HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND)||hr==HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND))return false;
    check(hr,"Buscar tarea");TASK_STATE state=TASK_STATE_UNKNOWN;check(task->get_State(&state),"Estado de la tarea de reloj");return state==TASK_STATE_RUNNING||state==TASK_STATE_QUEUED;}
void enableClockTask(){enableClockTaskFor(exePath());}
static void registerClockTask(const std::wstring& p,const std::wstring& userSid,bool installer){
    Scheduler s(userSid);checkLegacyTask(s); const auto u=xml(s.user),dir=p.substr(0,p.find_last_of(L'\\'));
    // Same triggers and normal user privilege as the proven script; no repetition interval.
    const std::wstring definition=L"<?xml version=\"1.0\" encoding=\"UTF-16\"?><Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\"><RegistrationInfo><Description>AjazzControl: sincroniza reloj AJ159 APEX sin proceso residente.</Description></RegistrationInfo><Triggers>"
        L"<LogonTrigger><Enabled>true</Enabled><UserId>"+u+L"</UserId><Delay>PT10S</Delay></LogonTrigger>"
        L"<EventTrigger><Enabled>true</Enabled><Subscription>"+xml(L"<QueryList><Query Id=\"0\" Path=\"System\"><Select Path=\"System\">*[System[(Provider[@Name='Microsoft-Windows-Power-Troubleshooter'] and EventID=1) or (Provider[@Name='Microsoft-Windows-Kernel-Power'] and (EventID=107 or EventID=507))]]</Select></Query></QueryList>")+L"</Subscription><Delay>PT10S</Delay></EventTrigger>"
        L"<SessionStateChangeTrigger><Enabled>true</Enabled><UserId>"+u+L"</UserId><Delay>PT10S</Delay><StateChange>SessionUnlock</StateChange></SessionStateChangeTrigger></Triggers>"
        L"<Principals><Principal id=\"Author\"><UserId>"+u+L"</UserId><LogonType>InteractiveToken</LogonType><RunLevel>LeastPrivilege</RunLevel></Principal></Principals>"
        L"<Settings><MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy><DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries><StopIfGoingOnBatteries>false</StopIfGoingOnBatteries><StartWhenAvailable>true</StartWhenAvailable><AllowStartOnDemand>true</AllowStartOnDemand><Enabled>true</Enabled><WakeToRun>false</WakeToRun><ExecutionTimeLimit>PT2M</ExecutionTimeLimit></Settings>"
        L"<Actions Context=\"Author\"><Exec><Command>"+xml(p)+L"</Command><Arguments>--auto-clock</Arguments><WorkingDirectory>"+xml(dir)+L"</WorkingDirectory></Exec></Actions></Task>";
    Bstr name(s.name),text(definition),user(s.user); VARIANT account{},empty{};account.vt=VT_BSTR;account.bstrVal=user.v;ComPtr<IRegisteredTask> task;
    check(s.folder->RegisterTask(name.v,text.v,TASK_VALIDATE_ONLY,account,empty,TASK_LOGON_INTERACTIVE_TOKEN,empty,task.GetAddressOf()),"Validar tarea"); task.Reset();
    // Explicit access for the task owner so the unelevated UI can manage it.
    Bstr acl(L"D:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;FA;;;"+s.user+L")"); VARIANT security{};security.vt=VT_BSTR;security.bstrVal=acl.v;
    const auto hr=s.folder->RegisterTask(name.v,text.v,TASK_CREATE_OR_UPDATE,account,empty,TASK_LOGON_INTERACTIVE_TOKEN,installer?security:empty,task.GetAddressOf()); check(hr,"Registrar tarea"); if(hr!=S_OK||!task) throw std::runtime_error("Tarea registrada con advertencia; revisa el Programador de tareas.");
}
void ensureClockTask(){const auto owner=sid();const auto path=exePath();bool good=false;{
    Scheduler s(owner);checkLegacyTask(s);Bstr name(s.name);ComPtr<IRegisteredTask> task;
    if(SUCCEEDED(s.folder->GetTask(name.v,task.GetAddressOf()))&&task){VARIANT_BOOL enabled=VARIANT_FALSE;ComPtr<ITaskDefinition> def;ComPtr<IActionCollection> actions;ComPtr<IAction> action;ComPtr<IExecAction> exec;
        if(SUCCEEDED(task->get_Enabled(&enabled))&&enabled==VARIANT_TRUE&&SUCCEEDED(task->get_Definition(def.GetAddressOf()))&&SUCCEEDED(def->get_Actions(actions.GetAddressOf()))&&SUCCEEDED(actions->get_Item(1,action.GetAddressOf()))&&SUCCEEDED(action.As(&exec))){BSTR value=nullptr;if(SUCCEEDED(exec->get_Path(&value))&&value){BSTR args=nullptr;const auto attr=GetFileAttributesW(value);if(SUCCEEDED(exec->get_Arguments(&args))&&args){good=attr!=INVALID_FILE_ATTRIBUTES&&!(attr&FILE_ATTRIBUTE_DIRECTORY)&&std::wstring(args)==L"--auto-clock";SysFreeString(args);}SysFreeString(value);}}
    }}if(!good)registerClockTask(path,owner,false);
}
void enableClockTaskFor(const std::wstring& p){registerClockTask(p,sid(),false);}
void enableClockTaskForUser(const std::wstring& p,const std::wstring& userSid){registerClockTask(p,userSid,true);}
void disableClockTask(){disableClockTaskForUser(sid());}
void disableClockTaskForUser(const std::wstring& userSid){Scheduler s(userSid); Bstr name(s.name); ComPtr<IRegisteredTask> task; auto hr=s.folder->GetTask(name.v,task.GetAddressOf()); if(hr==HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND)) return; check(hr,"Buscar tarea"); check(task->put_Enabled(VARIANT_FALSE),"Deshabilitar tarea"); hr=task->Stop(0); if(hr!=SCHED_E_TASK_NOT_RUNNING) check(hr,"Detener tarea"); check(s.folder->DeleteTask(name.v,0),"Eliminar tarea");}
}
