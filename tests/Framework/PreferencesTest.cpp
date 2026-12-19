// Tests for Preferences, which stores values as JSON in
// Environment::GetAppDataPath(name, "preferences"). On Linux and macOS the
// PreferencesTests CTest entry in tests/CMakeLists.txt points XDG_DATA_HOME
// (Linux) and HOME (macOS) at the build directory, so these cases run only from
// there. On Windows they use the user's AppData and remove what they write. On
// the web the app data directory is in memory under Node.
#include <Bibim/Config.h>
#include <Bibim/Any.h>
#include <Bibim/Environment.h>
#include <Bibim/FileStream.h>
#include <Bibim/Preferences.h>
#include <doctest.h>
#include <cstdio>
#include <vector>
#if defined(BIBIM_PLATFORM_WINDOWS)
#   include <direct.h>
#else
#   include <unistd.h>
#endif

using namespace Bibim;

namespace
{
    class AppDataCleanup
    {
        public:
            explicit AppDataCleanup(const char* name)
                : name(name)
            {
            }

            ~AppDataCleanup()
            {
                const String path = Environment::GetAppDataPath(name, "preferences");
                std::remove(path.CStr());
                const String directory(path.CStr(), 0, path.ReverseFind('/'));
#if defined(BIBIM_PLATFORM_WINDOWS)
                _rmdir(directory.CStr());
#else
                rmdir(directory.CStr());
#endif
            }

            const char* const name;
    };

    void WriteFile(const String& path, const char* text, int length)
    {
        FileStreamPtr stream = new FileStream(path, FileStream::WriteOnly);
        REQUIRE(stream->CanWrite());
        REQUIRE(stream->Write(text, length) == length);
    }

    void WriteFile(const String& path, const char* text)
    {
        WriteFile(path, text, String(text).GetLength());
    }

    String ReadFile(const String& path)
    {
        FileStreamPtr stream = new FileStream(path, FileStream::ReadOnly);
        REQUIRE(stream->CanRead());
        const int length = stream->GetLength();
        std::vector<char> buffer(length + 1, '\0');
        REQUIRE(stream->Read(buffer.data(), length) == length);
        return String(buffer.data(), 0, length);
    }
}

TEST_CASE("Preferences reads back committed values")
{
    const AppDataCleanup app("BibimTestsRoundTrip");
    {
        Preferences preferences(app.name);
        preferences.SetValue("volume", Any(3));
        preferences.SetValue("fullscreen", Any::True);
        preferences.SetValue("name", Any(String("bibim")));
        preferences.Commit();
    }

    Preferences preferences(app.name);
    CHECK(preferences.GetValue("volume") == Any(3));
    CHECK(preferences.GetValue("fullscreen") == Any::True);
    CHECK(preferences.GetValue("name") == Any(String("bibim")));
    CHECK(preferences.GetValue("missing") == Any::Void);
}

TEST_CASE("Preferences treats an empty file as no values")
{
    const AppDataCleanup app("BibimTestsEmpty");
    WriteFile(Environment::GetAppDataPath(app.name, "preferences"), "", 0);

    Preferences preferences(app.name);
    CHECK(preferences.GetValue("volume") == Any::Void);
}

TEST_CASE("Preferences writes a compact JSON object with keys in order")
{
    const AppDataCleanup app("BibimTestsFormat");
    {
        Preferences preferences(app.name);
        preferences.SetValue("volume", Any(-3));
        preferences.SetValue("fullscreen", Any::False);
        preferences.SetValue("name", Any(String("bibim")));
        preferences.Commit();
    }

    const String text = ReadFile(Environment::GetAppDataPath(app.name, "preferences"));
    CHECK(text == "{\"fullscreen\":false,\"name\":\"bibim\",\"volume\":-3}");
    CHECK(text.GetLength() == 47);
}

TEST_CASE("Preferences reads back strings that need escaping")
{
    const AppDataCleanup app("BibimTestsEscape");
    const String special("quote\" backslash\\ slash/ newline\n tab\t \xed\x95\x9c\xea\xb8\x80");
    {
        Preferences preferences(app.name);
        preferences.SetValue("key \"with\" quotes", Any(special));
        preferences.Commit();
    }

    Preferences preferences(app.name);
    CHECK(preferences.GetValue("key \"with\" quotes") == Any(special));
}

TEST_CASE("Preferences reads a hand-written file")
{
    const AppDataCleanup app("BibimTestsHandWritten");
    WriteFile(Environment::GetAppDataPath(app.name, "preferences"),
              "{\n"
              "    \"on\": true,\n"
              "    \"off\": false,\n"
              "    \"count\": 2147483647,\n"
              "    \"low\": -2147483648,\n"
              "    \"text\": \"a\\u00e9\\ud55c\\/\\\"\",\n"
              "    \"nothing\": null,\n"
              "    \"list\": [1, 2],\n"
              "    \"child\": {\"x\": 1}\n"
              "}\n");

    Preferences preferences(app.name);
    CHECK(preferences.GetValue("on") == Any::True);
    CHECK(preferences.GetValue("off") == Any::False);
    CHECK(preferences.GetValue("count") == Any(2147483647));
    CHECK(preferences.GetValue("low") == Any(-2147483647 - 1));
    CHECK(preferences.GetValue("text") == Any(String("a\xc3\xa9\xed\x95\x9c/\"")));
    CHECK(preferences.GetValue("nothing") == Any::Void);
    CHECK(preferences.GetValue("list") == Any::Void);
    CHECK(preferences.GetValue("child") == Any::Void);
}

TEST_CASE("Preferences treats a malformed file as no values")
{
    const AppDataCleanup app("BibimTestsMalformed");
    WriteFile(Environment::GetAppDataPath(app.name, "preferences"), "{\"volume\": 3,");

    Preferences preferences(app.name);
    CHECK(preferences.GetValue("volume") == Any::Void);
}

TEST_CASE("Preferences treats a file whose root is not an object as no values")
{
    const AppDataCleanup app("BibimTestsNotObject");
    const char* const roots[] = { "3", "\"text\"", "[1, 2]", "null" };
    for (const char* root : roots)
    {
        CAPTURE(root);
        WriteFile(Environment::GetAppDataPath(app.name, "preferences"), root);

        Preferences preferences(app.name);
        CHECK(preferences.GetValue("volume") == Any::Void);
    }
}

TEST_CASE("Preferences skips numbers that are not ints")
{
    const AppDataCleanup app("BibimTestsNumbers");
    WriteFile(Environment::GetAppDataPath(app.name, "preferences"),
              "{\"real\": 1.5, \"big\": 2147483648, \"small\": -2147483649, \"huge\": 18446744073709551615, \"ok\": 7}");

    Preferences preferences(app.name);
    CHECK(preferences.GetValue("real") == Any::Void);
    CHECK(preferences.GetValue("big") == Any::Void);
    CHECK(preferences.GetValue("small") == Any::Void);
    CHECK(preferences.GetValue("huge") == Any::Void);
    CHECK(preferences.GetValue("ok") == Any(7));
}

TEST_CASE("Preferences reads back ints at the limits")
{
    const AppDataCleanup app("BibimTestsIntLimits");
    {
        Preferences preferences(app.name);
        preferences.SetValue("max", Any(2147483647));
        preferences.SetValue("min", Any(-2147483647 - 1));
        preferences.Commit();
    }

    Preferences preferences(app.name);
    CHECK(preferences.GetValue("max") == Any(2147483647));
    CHECK(preferences.GetValue("min") == Any(-2147483647 - 1));
}
