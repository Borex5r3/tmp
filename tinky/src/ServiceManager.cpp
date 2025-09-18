#include "ServiceManager.hpp"
#include "ServiceRuntime.hpp"
#include "Utils.hpp" // for FormatErrorMessage, GetCurrentExecutablePath, BuildBinaryPathWithArg
#include <windows.h>
#include <winsvc.h>
#include <iostream>

const wchar_t *kServiceName = L"tinky";

namespace Tinky
{

    bool InstallService()
    {
        const std::wstring exe = GetCurrentExecutablePath();
        if (exe.empty())
        {
            std::wcerr << L"[install] Failed to get executable path.\n";
            return false;
        }

        const std::wstring bin = exe;

        // SC_HANDLE OpenSCManager(LPCWSTR lpMachineName,LPCWSTR lpDatabaseName,DWORD   dwDesiredAccess);
        SC_HANDLE scm = ::OpenSCManager(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);
        if (!scm)
        {
            const DWORD err = ::GetLastError();
            std::wcerr << L"[install] OpenSCManager failed (" << err << L"): " << FormatErrorMessage(err) << L"\n";
            return false;
        }

        SC_HANDLE svc = ::CreateService(
            scm, kServiceName, kServiceName,
            SERVICE_ALL_ACCESS, SERVICE_WIN32_OWN_PROCESS,
            SERVICE_DEMAND_START, SERVICE_ERROR_NORMAL,
            bin.c_str(), nullptr, nullptr, nullptr, nullptr, nullptr);

        if (!svc)
        {
            const DWORD err = ::GetLastError();
            if (err == ERROR_SERVICE_EXISTS)
                std::wcout << L"Service {" << kServiceName << L"} is already installed.\n";
            else
                std::wcerr << L"[install] CreateService failed (" << err << L"): " << FormatErrorMessage(err) << L"\n";
            ::CloseServiceHandle(scm);
            return err == ERROR_SERVICE_EXISTS;
        }

        ::CloseServiceHandle(svc);
        ::CloseServiceHandle(scm);
        std::wcout << L"Service {" << kServiceName << L"} installed successfully.\n";
        return true;
    }

    // Start the service
    bool StartService()
    {
        SERVICE_STATUS_PROCESS sStatus;
        DWORD bytesNeeded;
        SC_HANDLE scm = OpenSCManager(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);

        if (!scm)
        {
            std::wcerr << L"OpenSCManager failed\n";
            return false;
        }

        SC_HANDLE svc = OpenService(scm, kServiceName, SC_MANAGER_ALL_ACCESS);
        if (!svc)
        {
            std::wcerr << L"OpenService failed\n";
            CloseServiceHandle(scm);
            return false;
        }

        // Check the current service status
        if (QueryServiceStatusEx(svc, SC_STATUS_PROCESS_INFO, (LPBYTE)&sStatus, sizeof(sStatus), &bytesNeeded))
        {
            if (sStatus.dwCurrentState == SERVICE_RUNNING || sStatus.dwCurrentState == SERVICE_START_PENDING)
            {
                printf("Service is already running.\n");
                CloseServiceHandle(svc);
                CloseServiceHandle(scm);
                return true; // No need to start again
            }
        }

        if (!::StartService(svc, 0, nullptr))
        {
            DWORD err = GetLastError();
            if (err != ERROR_SERVICE_ALREADY_RUNNING)
            {
                std::wcerr << L"StartService failed (" << err << L"): " << FormatErrorMessage(err) << L"\n";
                CloseServiceHandle(svc);
                CloseServiceHandle(scm);
                return false;
            }
        }

        std::wcout << L"Service {" << kServiceName << "} started successfully.\n";
        CloseServiceHandle(svc);
        CloseServiceHandle(scm);
        return true;
    }

    // Stops the service
    bool StopService()
    {
        SC_HANDLE scm = ::OpenSCManager(nullptr, nullptr, SC_MANAGER_CONNECT);
        if (!scm)
        {
            const DWORD err = ::GetLastError();
            std::wcerr << L"[stop] OpenSCManager failed (" << err << L"): "
                       << FormatErrorMessage(err) << L"\n";
            return false;
        }

        SC_HANDLE svc = ::OpenService(scm, kServiceName, SERVICE_STOP | SERVICE_QUERY_STATUS);
        if (!svc)
        {
            const DWORD err = ::GetLastError();
            if (err == ERROR_SERVICE_DOES_NOT_EXIST)
            {
                std::wcout << L"Service {" << kServiceName << L"} does not exist.\n";
            }
            else
            {
                std::wcerr << L"[stop] OpenService failed (" << err << L"): "
                           << FormatErrorMessage(err) << L"\n";
            }
            ::CloseServiceHandle(scm);
            return false;
        }

        SERVICE_STATUS status;
        if (::QueryServiceStatus(svc, &status))
        {
            if (status.dwCurrentState != SERVICE_STOPPED)
            {
                std::wcout << L"[stop] Stopping service...\n";
                if (!::ControlService(svc, SERVICE_CONTROL_STOP, &status))
                {
                    const DWORD err = ::GetLastError();
                    std::wcerr << L"[stop] ControlService failed (" << err << L"): "
                               << FormatErrorMessage(err) << L"\n";
                    ::CloseServiceHandle(svc);
                    ::CloseServiceHandle(scm);
                    return false;
                }

                // Wait until the service is actually stopped
                while (::QueryServiceStatus(svc, &status) && status.dwCurrentState != SERVICE_STOPPED)
                {
                    ::Sleep(500);
                }
                std::wcout << L"Service {" << kServiceName << "} stopped.\n";
            }
            else
            {
                std::wcout << L"Service {" << kServiceName << "} is already stopped.\n";
            }
        }

        ::CloseServiceHandle(svc);
        ::CloseServiceHandle(scm);
        return true;
    }

    // Deletes the service from the SCM database.

    bool DeleteService()
    {
        // Stop the service first
        StopService();

        SC_HANDLE scm = ::OpenSCManager(nullptr, nullptr, SC_MANAGER_CONNECT);
        if (!scm)
        {
            const DWORD err = ::GetLastError();
            std::wcerr << L"[delete] OpenSCManager failed (" << err << L"): "
                       << FormatErrorMessage(err) << L"\n";
            return false;
        }

        SC_HANDLE svc = ::OpenService(scm, kServiceName, DELETE | SERVICE_QUERY_STATUS | SERVICE_STOP);
        if (!svc)
        {
            const DWORD err = ::GetLastError();
            if (err == ERROR_SERVICE_DOES_NOT_EXIST)
            {
                std::wcout << L"Service {" << kServiceName << L"} does not exist.\n";
            }
            else
            {
                std::wcerr << L"[delete] OpenService failed (" << err << L"): "
                           << FormatErrorMessage(err) << L"\n";
            }
            ::CloseServiceHandle(scm);
            return false;
        }

        if (!::DeleteService(svc))
        {
            const DWORD err = ::GetLastError();
            std::wcerr << L"[delete] DeleteService failed (" << err << L"): "
                       << FormatErrorMessage(err) << L"\n";
            ::CloseServiceHandle(svc);
            ::CloseServiceHandle(scm);
            return false;
        }

        std::wcout << L"Service {" << kServiceName << L"} deleted successfully.\n";
        ::CloseServiceHandle(svc);
        ::CloseServiceHandle(scm);
        return true;
    }
}