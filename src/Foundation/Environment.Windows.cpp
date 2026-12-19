#include <Bibim/Config.h>
#if (defined(BIBIM_PLATFORM_WINDOWS))

#include <Bibim/Environment.Windows.h>
#include <Bibim/Unicode.Windows.h>
#include <windows.h>
#include <shlobj.h>

namespace Bibim
{
    Environment Environment::PrivateInstance;

    Environment::Environment()
    {
        {
            const LCID locale = ::GetUserDefaultLCID();
            const WORD langID = LOWORD(locale);
            switch (langID)
            {
                case MAKELANGID(LANG_KOREAN, SUBLANG_KOREAN):
                    localeName = "ko-KR";
                    break;
                case MAKELANGID(LANG_JAPANESE, SUBLANG_JAPANESE_JAPAN):
                    localeName = "ja-JP";
                    break;
                default:
                    localeName = "en-US";
                    break;
            }
        }

        {
            const DWORD wideWorkingDirectoryLength = ::GetCurrentDirectoryW(0, nullptr);
            wchar_t* wideWorkingDirectoryBuffer = BBStackAlloc(wchar_t, wideWorkingDirectoryLength);

            ::GetCurrentDirectoryW(wideWorkingDirectoryLength, wideWorkingDirectoryBuffer);
            wideWorkingDirectoryBuffer[wideWorkingDirectoryLength - 1] = '\0';

            workingDirectory = UTF16ToUTF8(wideWorkingDirectoryBuffer);
            workingDirectory.Replace('\\', '/');

            BBStackFree(wideWorkingDirectoryBuffer);
        }

        {
            wchar_t appDataDirectoryBuffer[MAX_PATH];
            HRESULT result = ::SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT,
                                                appDataDirectoryBuffer);
            if (result == S_OK)
            {
                appDataDirectoryBase = UTF16ToUTF8(appDataDirectoryBuffer);
                appDataDirectoryBase.Replace('\\', '/');
            }
        }
    }

    String Environment::GetAppDataPath(const String& appName, const String& filename)
    {
        const String directory = PrivateInstance.appDataDirectoryBase + "/" + appName;

        const std::wstring wideDirectory = UTF8ToUTF16(directory);
        DWORD attributes = ::GetFileAttributesW(wideDirectory.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES)
        {
            if (::CreateDirectoryW(wideDirectory.c_str(), nullptr))
                return directory + "/" + filename;
            else
                return PrivateInstance.workingDirectory + "/" + filename;
        }
        else if ((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
            return directory + "/" + filename;
        else
            return PrivateInstance.workingDirectory + "/" + filename;
    }
}

#endif
