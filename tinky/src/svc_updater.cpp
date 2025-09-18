#define _CRT_SECURE_NO_WARNINGS
#include <Windows.h>
#include <iostream>
#include <filesystem>
#include <thread>

bool StartServiceByName(const wchar_t *serviceName)
{
    SC_HANDLE scm = OpenSCManager(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm)
        return false;

    SC_HANDLE svc = OpenService(scm, serviceName, SERVICE_START);
    if (!svc)
    {
        CloseServiceHandle(scm);
        return false;
    }

    bool success = StartService(svc, 0, nullptr) != 0;

    CloseServiceHandle(svc);
    CloseServiceHandle(scm);
    return success;
}

bool IsServiceRunning(const wchar_t *serviceName)
{
    SC_HANDLE scm = OpenSCManager(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm)
        return false;

    SC_HANDLE svc = OpenService(scm, serviceName, SERVICE_QUERY_STATUS);
    if (!svc)
    {
        CloseServiceHandle(scm);
        return false;
    }

    SERVICE_STATUS_PROCESS ssp{};
    DWORD bytesNeeded;
    bool running = false;

    if (QueryServiceStatusEx(svc, SC_STATUS_PROCESS_INFO,
                             reinterpret_cast<LPBYTE>(&ssp),
                             sizeof(ssp), &bytesNeeded))
    {
        running = (ssp.dwCurrentState == SERVICE_RUNNING);
    }

    CloseServiceHandle(svc);
    CloseServiceHandle(scm);
    return running;
}

int wmain(int argc, wchar_t *argv[])
{
    if (argc < 4)
    {
        std::wcerr << L"Usage: svc_updater.exe <service_name> <old_path> <new_path>\n";
        return 1;
    }

    // --- Setup logging to file ---
    std::filesystem::create_directories(L"Z:"); // ensure folder exists
    FILE *logFile = _wfreopen(L"Z:\\svc_updater.log", L"a+", stderr);
    if (!logFile)
    {
        // fallback if logging fails
        return 1;
    }

    // Optional: also redirect stdout if you want all output in the same file
    _wfreopen(L"Z:\\svc_updater.log", L"a+", stdout);

    std::wcerr << L"=== svc_updater started ===\n";

    const wchar_t *serviceName = argv[1];
    const wchar_t *oldPath = argv[2];
    const wchar_t *newPath = argv[3];
    std::wstring backupPath = std::wstring(oldPath) + L".bak";

    SC_HANDLE scm = OpenSCManager(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm)
    {
        std::wcerr << L"OpenSCManager failed: " << GetLastError() << L"\n";
        return 1;
    }

    // Step 0: Stop service if running
    SC_HANDLE svc = OpenService(scm, serviceName, SERVICE_STOP | SERVICE_QUERY_STATUS | SERVICE_START);
    if (svc)
    {
        SERVICE_STATUS status{};
        ControlService(svc, SERVICE_CONTROL_STOP, &status);
        DWORD waited = 0;
        while (QueryServiceStatus(svc, &status) && status.dwCurrentState != SERVICE_STOPPED && waited < 10000)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            waited += 500;
        }
        CloseServiceHandle(svc);
    }

    // Step 1: Backup old binary
    try
    {
        if (std::filesystem::exists(oldPath))
        {
            std::filesystem::copy_file(oldPath, backupPath,
                                       std::filesystem::copy_options::overwrite_existing);
        }

        // Step 2: Replace with new binary
        std::filesystem::copy_file(newPath, oldPath,
                                   std::filesystem::copy_options::overwrite_existing);
        std::filesystem::remove(newPath);
    }
    catch (std::filesystem::filesystem_error &e)
    {
        std::wcerr << L"[updater] File copy failed: " << e.what() << L"\n";
        // restore old binary if new copy failed
        if (std::filesystem::exists(backupPath))
        {
            std::filesystem::copy_file(backupPath, oldPath,
                                       std::filesystem::copy_options::overwrite_existing);
        }
        CloseServiceHandle(scm);
        return 1;
    }

    // Step 3: Start service and check status
    svc = OpenService(scm, serviceName, SERVICE_START | SERVICE_QUERY_STATUS);
    if (!svc)
    {
        std::wcerr << L"[updater] Cannot open service\n";
        if (std::filesystem::exists(backupPath))
        {
            std::filesystem::copy_file(backupPath, oldPath,
                                       std::filesystem::copy_options::overwrite_existing);
            StartServiceByName(serviceName);
        }
        CloseServiceHandle(scm);
        return 1;
    }

    if (!StartService(svc, 0, nullptr))
    {
        std::wcerr << L"[updater] Service failed to start\n";
        std::wcerr << backupPath << L"\n";
        if (std::filesystem::exists(backupPath))
        {
            // std::wcerr << L"[updater] Rolling back to previous version\n";
            // std::filesystem::copy_file(backupPath, oldPath,
            //                            std::filesystem::copy_options::overwrite_existing);
            // std::wcerr << L"[updater] Restarting service\n";
            // StartServiceByName(serviceName);
            // std::wcerr << L"[updater] Rollback complete\n";
            bool rollbackSuccess = false;
            for (int i = 0; i < 5 && !rollbackSuccess; ++i)
            {
                try
                {
                    std::filesystem::copy_file(
                        backupPath,
                        oldPath,
                        std::filesystem::copy_options::overwrite_existing);
                    rollbackSuccess = true;
                }
                catch (const std::filesystem::filesystem_error &e)
                {
                    std::wcerr << L"[updater] Rollback attempt " << i + 1
                               << L" failed: " << e.what() << L"\n";
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                }
            }
            StartServiceByName(serviceName);
        }
        CloseServiceHandle(svc);
        CloseServiceHandle(scm);
        return 1;
    }

    // Step 4: Wait a few seconds and verify it stays running
    DWORD waited = 0;
    SERVICE_STATUS status{};
    while (QueryServiceStatus(svc, &status) && status.dwCurrentState != SERVICE_RUNNING && waited < 5000)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        waited += 500;
    }

    if (status.dwCurrentState != SERVICE_RUNNING)
    {
        std::wcerr << L"[updater] New service crashed, rolling back\n";
        if (std::filesystem::exists(backupPath))
        {
            std::filesystem::copy_file(backupPath, oldPath,
                                       std::filesystem::copy_options::overwrite_existing);
            StartServiceByName(serviceName);
        }
    }

    CloseServiceHandle(svc);
    CloseServiceHandle(scm);

    return 0;
}