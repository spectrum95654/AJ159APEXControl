#include "AutomationInternal.hpp"

namespace aj159apexcontrol::automation {

void registerClockTask(const std::wstring& p, const std::wstring& userSid, bool installer) {
    Scheduler s(userSid);
    checkLegacyTask(s);
    const auto u = xml(s.user), dir = p.substr(0, p.find_last_of(L'\\'));
    // Same triggers and normal user privilege as the proven script; no repetition interval.
    const std::wstring definition =
        L"<?xml version=\"1.0\" encoding=\"UTF-16\"?><Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\"><RegistrationInfo><Description>AjazzControl: sincroniza reloj AJ159 APEX sin proceso residente.</Description></RegistrationInfo><Triggers>"
        L"<LogonTrigger><Enabled>true</Enabled><UserId>" +
        u +
        L"</UserId><Delay>PT10S</Delay></LogonTrigger>"
        L"<EventTrigger><Enabled>true</Enabled><Subscription>" +
        xml(L"<QueryList><Query Id=\"0\" Path=\"System\"><Select Path=\"System\">*[System[(Provider[@Name='Microsoft-Windows-Power-Troubleshooter'] and EventID=1) or (Provider[@Name='Microsoft-Windows-Kernel-Power'] and (EventID=107 or EventID=507))]]</Select></Query></QueryList>") +
        L"</Subscription><Delay>PT10S</Delay></EventTrigger>"
        L"<SessionStateChangeTrigger><Enabled>true</Enabled><UserId>" +
        u +
        L"</UserId><Delay>PT10S</Delay><StateChange>SessionUnlock</StateChange></SessionStateChangeTrigger></Triggers>"
        L"<Principals><Principal id=\"Author\"><UserId>" +
        u +
        L"</UserId><LogonType>InteractiveToken</LogonType><RunLevel>LeastPrivilege</RunLevel></Principal></Principals>"
        L"<Settings><MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy><DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries><StopIfGoingOnBatteries>false</StopIfGoingOnBatteries><StartWhenAvailable>true</StartWhenAvailable><AllowStartOnDemand>true</AllowStartOnDemand><Enabled>true</Enabled><WakeToRun>false</WakeToRun><ExecutionTimeLimit>PT2M</ExecutionTimeLimit></Settings>"
        L"<Actions Context=\"Author\"><Exec><Command>" +
        xml(p) + L"</Command><Arguments>--auto-clock</Arguments><WorkingDirectory>" + xml(dir) +
        L"</WorkingDirectory></Exec></Actions></Task>";
    Bstr name(s.name), text(definition), user(s.user);
    VARIANT account{}, empty{};
    account.vt = VT_BSTR;
    account.bstrVal = user.v;
    ComPtr<IRegisteredTask> task;
    check(s.folder->RegisterTask(name.v, text.v, TASK_VALIDATE_ONLY, account, empty,
                                 TASK_LOGON_INTERACTIVE_TOKEN, empty, task.GetAddressOf()),
          "Validar tarea");
    task.Reset();
    // Explicit access for the task owner so the unelevated UI can manage it.
    Bstr acl(L"D:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;FA;;;" + s.user + L")");
    VARIANT security{};
    security.vt = VT_BSTR;
    security.bstrVal = acl.v;
    const auto hr = s.folder->RegisterTask(name.v, text.v, TASK_CREATE_OR_UPDATE, account, empty,
                                           TASK_LOGON_INTERACTIVE_TOKEN,
                                           installer ? security : empty, task.GetAddressOf());
    check(hr, "Registrar tarea");
    if (hr != S_OK || !task)
        throw std::runtime_error(
            "Tarea registrada con advertencia; revisa el Programador de tareas.");
}

}

namespace aj159apexcontrol {
using namespace automation;

void enableClockTask() {
    enableClockTaskFor(exePath());
}

void ensureClockTask() {
    const auto owner = sid();
    const auto path = exePath();
    bool good = false;
    {
        Scheduler s(owner);
        checkLegacyTask(s);
        Bstr name(s.name);
        ComPtr<IRegisteredTask> task;
        if (SUCCEEDED(s.folder->GetTask(name.v, task.GetAddressOf())) && task) {
            VARIANT_BOOL enabled = VARIANT_FALSE;
            ComPtr<ITaskDefinition> def;
            ComPtr<IActionCollection> actions;
            ComPtr<IAction> action;
            ComPtr<IExecAction> exec;
            if (SUCCEEDED(task->get_Enabled(&enabled)) && enabled == VARIANT_TRUE &&
                SUCCEEDED(task->get_Definition(def.GetAddressOf())) &&
                SUCCEEDED(def->get_Actions(actions.GetAddressOf())) &&
                SUCCEEDED(actions->get_Item(1, action.GetAddressOf())) &&
                SUCCEEDED(action.As(&exec))) {
                BSTR value = nullptr;
                if (SUCCEEDED(exec->get_Path(&value)) && value) {
                    BSTR args = nullptr;
                    const auto attr = GetFileAttributesW(value);
                    if (SUCCEEDED(exec->get_Arguments(&args)) && args) {
                        good = attr != INVALID_FILE_ATTRIBUTES &&
                               !(attr & FILE_ATTRIBUTE_DIRECTORY) &&
                               std::wstring(args) == L"--auto-clock";
                        SysFreeString(args);
                    }
                    SysFreeString(value);
                }
            }
        }
    }
    if (!good)
        registerClockTask(path, owner, false);
}

void enableClockTaskFor(const std::wstring& p) {
    registerClockTask(p, sid(), false);
}

void enableClockTaskForUser(const std::wstring& p, const std::wstring& userSid) {
    registerClockTask(p, userSid, true);
}

}
