#include "setup_internal.hpp"

namespace setup_app {

Handle::~Handle() {
    if (h && h != INVALID_HANDLE_VALUE)
        CloseHandle(h);
}
}
