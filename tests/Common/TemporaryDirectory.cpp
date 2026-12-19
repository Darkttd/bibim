#include "Common/TemporaryDirectory.h"
#include <Bibim/Config.h>
#include <doctest.h>

#if defined(BIBIM_PLATFORM_WINDOWS)
#   include <Bibim/Unicode.Windows.h>
#   include <windows.h>
#else
#   include <cstdio>
#   include <ftw.h>
#   include <stdlib.h>
#   include <unistd.h>
#endif

using namespace Bibim;

namespace
{
#if defined(BIBIM_PLATFORM_WINDOWS)
    void RemoveRecursively(const String& directory)
    {
        WIN32_FIND_DATAW data;
        HANDLE find = ::FindFirstFileW(UTF8ToUTF16(directory + "/*").c_str(), &data);
        if (find != INVALID_HANDLE_VALUE)
        {
            do
            {
                const String name = UTF16ToUTF8(data.cFileName);
                if (name == "." || name == "..")
                    continue;

                const String child = directory + "/" + name;
                if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                    RemoveRecursively(child);
                else
                    ::DeleteFileW(UTF8ToUTF16(child).c_str());
            } while (::FindNextFileW(find, &data));
            ::FindClose(find);
        }
        ::RemoveDirectoryW(UTF8ToUTF16(directory).c_str());
    }
#else
    int RemoveEntry(const char* entry, const struct stat*, int, struct FTW*)
    {
        return std::remove(entry);
    }
#endif
}

TemporaryDirectory::TemporaryDirectory()
{
#if defined(BIBIM_PLATFORM_WINDOWS)
    wchar_t base[MAX_PATH];
    REQUIRE(::GetTempPathW(MAX_PATH, base) != 0);
    String prefix = UTF16ToUTF8(base) + "BibimTests";
    prefix.Replace('\\', '/');
    for (int i = 0; path.IsEmpty() && i < 1000; i++)
    {
        const String candidate = String::CFormat("%s%lu-%d", prefix.CStr(), ::GetCurrentProcessId(), i);
        if (::CreateDirectoryW(UTF8ToUTF16(candidate).c_str(), nullptr))
            path = candidate;
    }
    REQUIRE_FALSE(path.IsEmpty());
#else
    char pattern[] = "/tmp/BibimTestsXXXXXX";
    REQUIRE(mkdtemp(pattern) != nullptr);
    path = pattern;
#endif
}

TemporaryDirectory::~TemporaryDirectory()
{
#if defined(BIBIM_PLATFORM_WINDOWS)
    RemoveRecursively(path);
#else
    nftw(path.CStr(), &RemoveEntry, 16, FTW_DEPTH | FTW_PHYS);
#endif
}

String TemporaryDirectory::Get(const char* name) const
{
    return path + "/" + name;
}
