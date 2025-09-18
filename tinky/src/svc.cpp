#include "ServiceManager.hpp"
#include "Utils.hpp" // for FormatErrorMessage, GetCurrentExecutablePath, BuildBinaryPath
#include "ServiceRuntime.hpp"
#include <iostream>
#include <string>

int wmain(int argc, wchar_t *argv[])
{
    if (argc == 1)
    {
        SERVICE_TABLE_ENTRYW dispatchTable[] =
            {
                { const_cast<LPWSTR>(kServiceName), (LPSERVICE_MAIN_FUNCTIONW)ServiceMain},
                {nullptr, nullptr}};

        if (!StartServiceCtrlDispatcherW(dispatchTable))
        {
            const DWORD err = GetLastError();
            std::wcerr << L"StartServiceCtrlDispatcher failed (" << err << L"): " << Tinky::FormatErrorMessage(err) << L"\n";
            return 1;
        }

        return 0;
    }

    if (argc < 2)
    {
        std::wcout << L"Usage:\n  svc.exe install\n  svc.exe start\n  svc.exe stop\n  svc.exe delete\n";
        return 1;
    }

    const std::wstring cmd = argv[1];
    if (cmd == L"install")
        return Tinky::InstallService() ? 0 : 2;
    if (cmd == L"stop")
        return Tinky::StopService() ? 0 : 2;
    if (cmd == L"delete")
        return Tinky::DeleteService() ? 0 : 2;
    if (cmd == L"start")
        return Tinky::StartService() ? 0 : 2;

    std::wcerr << L"Unknown command: '" << cmd << L"'\n";
    std::wcerr << L"Usage:\n  svc.exe install\n  svc.exe start\n  svc.exe stop\n  svc.exe delete\n";
    return 1;
}