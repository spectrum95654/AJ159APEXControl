#include "AutomationInternal.hpp"

namespace aj159apexcontrol::automation {

void checkLegacyTask(Scheduler& s) {
    Bstr name(L"AJ159APEXControl-Reloj-" + s.user);
    ComPtr<IRegisteredTask> task;
    const auto hr = s.folder->GetTask(name.v, task.GetAddressOf());
    if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) ||
        hr == HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND))
        return;
    check(hr, "Comprobar tarea de reloj anterior");
    VARIANT_BOOL enabled = VARIANT_FALSE;
    check(task->get_Enabled(&enabled), "Comprobar estado de tarea anterior");
    if (enabled == VARIANT_TRUE)
        throw std::runtime_error(
            "Desinstala AJ159APEXControl o deshabilita su tarea de reloj antes de activar AjazzControl. No se duplicará la sincronización.");
}

}

namespace aj159apexcontrol {
using namespace automation;

void verifyNoLegacyClockTaskForUser(const std::wstring& owner) {
    Scheduler s(owner);
    checkLegacyTask(s);
}

std::wstring interactiveUserSid() {
    // An elevated installer may have been started with another account's credentials.
    // Resolve the desktop shell's user, not the elevated token's user.
    const HWND shell = GetShellWindow();
    DWORD pid = 0;
    if (!shell || !GetWindowThreadProcessId(shell, &pid) || !pid)
        throw std::runtime_error(
            "No se pudo identificar la cuenta del escritorio. Ejecuta el instalador desde una sesión interactiva.");
    DWORD session = 0, ownSession = 0;
    if (!ProcessIdToSessionId(pid, &session) ||
        !ProcessIdToSessionId(GetCurrentProcessId(), &ownSession) || session != ownSession)
        throw std::runtime_error("No se pudo verificar la sesión del escritorio.");
    Handle process;
    process.v = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process.v)
        throw std::runtime_error("No se pudo identificar la cuenta del escritorio.");
    return processSid(process.v);
}

bool clockTaskRunningForUser(const std::wstring& owner) {
    Scheduler s(owner);
    Bstr name(s.name);
    ComPtr<IRegisteredTask> task;
    const auto hr = s.folder->GetTask(name.v, task.GetAddressOf());
    if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) ||
        hr == HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND))
        return false;
    check(hr, "Buscar tarea");
    TASK_STATE state = TASK_STATE_UNKNOWN;
    check(task->get_State(&state), "Estado de la tarea de reloj");
    return state == TASK_STATE_RUNNING || state == TASK_STATE_QUEUED;
}

}
