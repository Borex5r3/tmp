#include "Utils.hpp"

namespace Tinky
{
    std::wstring FormatErrorMessage(DWORD code)
    {
        LPWSTR buffer = nullptr;
        const DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
        const DWORD lang = MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT);
        const DWORD len = ::FormatMessageW(flags, nullptr, code, lang, reinterpret_cast<LPWSTR>(&buffer), 0, nullptr);
        std::wstring msg;
        if (len != 0 && buffer != nullptr)
        {
            msg.assign(buffer, buffer + len);
            ::LocalFree(buffer);
        }
        else
        {
            msg = L"Unknown error";
        }
        return msg;
    }

    std::wstring GetCurrentExecutablePath()
    {
        std::wstring buf;
        buf.resize(32768);
        const DWORD copied = ::GetModuleFileNameW(nullptr, &buf[0], static_cast<DWORD>(buf.size()));
        if (copied == 0) return L"";
        buf.resize(copied);
        return buf;
    }

    std::wstring BuildBinaryPathWithArg(const std::wstring &exePath, const std::wstring &arg)
    {
        std::wstring s;
        s.reserve(exePath.size() + arg.size() + 4U);
        s.push_back(L'"');
        s.append(exePath);
        s.push_back(L'"');
        if (!arg.empty())
        {
            s.push_back(L' ');
            s.append(arg);
        }
        return s;
    }
}