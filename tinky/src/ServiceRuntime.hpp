#pragma once
#include <windows.h>
#include <winsvc.h>
#include <iostream>
#include <string>
#include <thread>
#include <wtsapi32.h>
#include <chrono>
#include "Utils.hpp"
#include <tlhelp32.h>
#include <memory>
#include "ServiceManager.hpp"
#pragma comment(lib, "Wtsapi32.lib")
#include <filesystem>
#include <fstream>

// Service entry point (called by SCM when service starts)
void WINAPI ServiceMain(DWORD argc, LPWSTR* argv);

// Control handler (called by SCM for stop/pause/etc.)
void WINAPI ServiceCtrlHandler(DWORD ctrl);

// Report service status updates to SCM
void ReportServiceStatus(DWORD state, DWORD win32ExitCode, DWORD waitHint);

extern SERVICE_STATUS_HANDLE gStatusHandle;
extern SERVICE_STATUS gStatus;
extern DWORD taskProcessID;