#pragma once
#include <string>
#include <windows.h>
#include <winsvc.h>

namespace Tinky
{
    std::wstring FormatErrorMessage(DWORD code);
    std::wstring GetCurrentExecutablePath();
    std::wstring BuildBinaryPathWithArg(const std::wstring &exePath, const std::wstring &arg);
}