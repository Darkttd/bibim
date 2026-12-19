// Tests for Environment. Linux and macOS read the process environment once, at
// static initialization, so there these cases run only from the Environment*
// CTest entries in tests/CMakeLists.txt, which set the variables and pass the
// expected results in BIBIM_EXPECTED_LOCALE and BIBIM_EXPECTED_APPDATA.
// Windows asks the system, and the cases compare with what other calls report.
#include <Bibim/Config.h>
#include <Bibim/Environment.h>
#include <doctest.h>
#include <cstdlib>
#include <string>
#if defined(BIBIM_PLATFORM_WINDOWS)
#   include <Bibim/Unicode.Windows.h>
#   include <direct.h>
#   include <windows.h>
#else
#   include <sys/stat.h>
#   include <unistd.h>
#endif

using namespace Bibim;

namespace
{
    std::string ReadVariable(const char* name)
    {
        const char* value = std::getenv(name);
        REQUIRE_MESSAGE(value != nullptr, name << " is not set");
        return value;
    }

#if defined(BIBIM_PLATFORM_WINDOWS)
    std::string WithSlashes(std::string path)
    {
        for (char& c : path)
        {
            if (c == '\\')
                c = '/';
        }
        return path;
    }

    std::string GetExpectedLocale()
    {
        wchar_t name[LOCALE_NAME_MAX_LENGTH];
        REQUIRE(::GetUserDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH) > 0);
        if (std::wstring(name) == L"ko-KR")
            return "ko-KR";
        if (std::wstring(name) == L"ja-JP")
            return "ja-JP";
        return "en-US";
    }

    // Environment converts wide paths to UTF-8, not to the ANSI code page.
    std::string GetExpectedAppData()
    {
        const wchar_t* appData = _wgetenv(L"APPDATA");
        REQUIRE(appData != nullptr);
        return WithSlashes(UTF16ToUTF8(appData).CStr());
    }

    std::string GetExpectedWorkingDirectory()
    {
        wchar_t* current = _wgetcwd(nullptr, 0);
        REQUIRE(current != nullptr);
        const std::string path = UTF16ToUTF8(current).CStr();
        std::free(current);
        return WithSlashes(path);
    }

    bool IsDirectory(const std::string& path)
    {
        const DWORD attributes = ::GetFileAttributesW(UTF8ToUTF16(path.c_str()).c_str());
        return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }

    void RemoveAppDirectory(const std::string& path)
    {
        ::RemoveDirectoryW(UTF8ToUTF16(path.c_str()).c_str());
    }
#else
    std::string GetExpectedLocale()
    {
        return ReadVariable("BIBIM_EXPECTED_LOCALE");
    }

    std::string GetExpectedAppData()
    {
        return ReadVariable("BIBIM_EXPECTED_APPDATA");
    }

    std::string GetExpectedWorkingDirectory()
    {
        char* current = getcwd(nullptr, 0);
        REQUIRE(current != nullptr);
        const std::string path = current;
        std::free(current);
        return path;
    }

    bool IsDirectory(const std::string& path)
    {
        struct stat status;
        return stat(path.c_str(), &status) == 0 && S_ISDIR(status.st_mode);
    }

    // The CTest entries put it under the build directory.
    void RemoveAppDirectory(const std::string&)
    {
    }
#endif
}

TEST_CASE("Environment maps the user's locale to a locale name")
{
    CHECK(std::string(Environment::GetLocaleName().CStr()) == GetExpectedLocale());
}

TEST_CASE("Environment uses the current directory as the working directory")
{
    CHECK(std::string(Environment::GetWorkingDirectory().CStr()) == GetExpectedWorkingDirectory());
}

TEST_CASE("Environment::GetAppDataPath creates the app directory under the data directory")
{
    const std::string expected = GetExpectedAppData() + "/BibimTests";
    CHECK(std::string(Environment::GetAppDataPath("BibimTests", "save").CStr()) == expected + "/save");
    CHECK(IsDirectory(expected));
    RemoveAppDirectory(expected);
}

TEST_CASE("Environment::GetAppDataPath takes a UTF-8 app name")
{
    const std::string expected = GetExpectedAppData() + "/비빔테스트";
    CHECK(std::string(Environment::GetAppDataPath("비빔테스트", "save").CStr()) == expected + "/save");
    CHECK(IsDirectory(expected));
    RemoveAppDirectory(expected);
}
