#include <Bibim/Config.h>
#if (defined(BIBIM_PLATFORM_WINDOWS))

#include <Bibim/Unicode.Windows.h>
#include <windows.h>

namespace Bibim
{
    std::wstring UTF8ToUTF16(const String& utf8)
    {
        const int length = utf8.GetLength();
        std::wstring utf16(::MultiByteToWideChar(CP_UTF8, 0, utf8.CStr(), length, nullptr, 0), L'\0');
        if (utf16.empty() == false)
            ::MultiByteToWideChar(CP_UTF8, 0, utf8.CStr(), length, &utf16[0], static_cast<int>(utf16.size()));
        return utf16;
    }

    String UTF16ToUTF8(const wchar_t* utf16)
    {
        const int length = ::WideCharToMultiByte(CP_UTF8, 0, utf16, -1, nullptr, 0, nullptr, nullptr);
        if (length <= 1)
            return String();

        char* utf8 = BBStackAlloc(char, length);
        ::WideCharToMultiByte(CP_UTF8, 0, utf16, -1, utf8, length, nullptr, nullptr);
        const String result = utf8;
        BBStackFree(utf8);
        return result;
    }
}

#endif
