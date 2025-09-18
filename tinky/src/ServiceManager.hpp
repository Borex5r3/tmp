#pragma once
#include <string>
#include <windows.h>
#include <winsvc.h>

namespace Tinky
{
    bool InstallService();
    bool StopService();
    bool DeleteService();
    bool StartService();
}

extern const wchar_t *kServiceName;