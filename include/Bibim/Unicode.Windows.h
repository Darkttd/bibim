#pragma once
#ifndef __BIBIM_UNICODE_WINDOWS_H__
#define __BIBIM_UNICODE_WINDOWS_H__

#include <Bibim/FWD.h>
#if (defined(BIBIM_PLATFORM_WINDOWS))

#include <Bibim/String.h>
#include <string>

namespace Bibim
{
    // Engine strings are UTF-8; the "A" Win32 functions read the ANSI code page.
    std::wstring UTF8ToUTF16(const String& utf8);
    String UTF16ToUTF8(const wchar_t* utf16);
}

#endif
#endif
