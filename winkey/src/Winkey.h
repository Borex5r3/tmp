#pragma once

// Target Windows 10
#ifndef WINVER
#define WINVER 0x0A00
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#include <windows.h>
#include <string>
#include <fstream>

struct WinkeyContext
{
    std::string logPath;
    std::string currentWindow;
    std::string previousWindow;
    HHOOK hookKeyboard = nullptr;
    HWINEVENTHOOK hookEvent = nullptr;
    std::ofstream *logStream = nullptr;

    WinkeyContext(const WinkeyContext &) = delete;
    WinkeyContext &operator=(const WinkeyContext &) = delete;

    inline WinkeyContext() = default;
};

extern WinkeyContext *g_winkey;

LRESULT CALLBACK KeyboardHook(int nCode, WPARAM wParam, LPARAM lParam);
void LogWindow(const SYSTEMTIME &st, const std::string &windowName);
void LogKey(const std::string &buffer, int vkCode);
void LogSession(const std::string &msg);
void CALLBACK WinEventProc(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD);
