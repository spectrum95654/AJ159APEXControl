#pragma once
#include <string>

namespace aj159apexcontrol {
void enableClockTask();
void ensureClockTask();
void enableClockTaskFor(const std::wstring& path);
void disableClockTask();
std::wstring interactiveUserSid();
void verifyNoLegacyClockTaskForUser(const std::wstring& userSid);
void enableClockTaskForUser(const std::wstring& path, const std::wstring& userSid);
void disableClockTaskForUser(const std::wstring& userSid);
bool clockTaskRunningForUser(const std::wstring& userSid);
}
