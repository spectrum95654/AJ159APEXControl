#include "AutomationInternal.hpp"

namespace aj159apexcontrol {
using namespace automation;

void disableClockTask() {
    disableClockTaskForUser(sid());
}

void disableClockTaskForUser(const std::wstring& userSid) {
    Scheduler s(userSid);
    Bstr name(s.name);
    ComPtr<IRegisteredTask> task;
    auto hr = s.folder->GetTask(name.v, task.GetAddressOf());
    if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND))
        return;
    check(hr, "Buscar tarea");
    check(task->put_Enabled(VARIANT_FALSE), "Deshabilitar tarea");
    hr = task->Stop(0);
    if (hr != SCHED_E_TASK_NOT_RUNNING)
        check(hr, "Detener tarea");
    check(s.folder->DeleteTask(name.v, 0), "Eliminar tarea");
}

}
