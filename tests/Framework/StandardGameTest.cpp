// StandardGame::Start builds the whole engine (UI, assets, Lua) and runs
// Startup::All(), so these cases run in their own CTest entry. Assets are read
// relative to the working directory, so each case works in a temporary one.
#include <Bibim/Config.h>
#include <Bibim/BinaryWriter.h>
#include <Bibim/FileStream.h>
#include <Bibim/StandardGame.h>
#include <Bibim/String.h>
#include <doctest.h>
#include <lua.hpp>
#include <cstring>
#include "Common/TemporaryDirectory.h"
#if defined(BIBIM_PLATFORM_WINDOWS)
#   include <direct.h>
#else
#   include <sys/stat.h>
#   include <unistd.h>
#endif
#if defined(BIBIM_USE_SDL3)
#   include "Platform/OffscreenVideo.h"
#endif

using namespace Bibim;

namespace
{
    class TestGame : public StandardGame
    {
        public:
            TestGame()
                : StandardGame(Point2(64, 48))
            {
                Start("BibimTests", "0", new LuaBase(this), false);
            }

        protected:
            virtual void ReloadScripts()
            {
            }
    };

    class TemporaryWorkingDirectory
    {
        public:
            TemporaryWorkingDirectory()
            {
                char current[4096];
#if defined(BIBIM_PLATFORM_WINDOWS)
                REQUIRE(_mkdir(directory.Get("Asset").CStr()) == 0);
                REQUIRE(_mkdir(directory.Get("Asset/Script").CStr()) == 0);
                REQUIRE(_getcwd(current, sizeof(current)) != nullptr);
                REQUIRE(_chdir(directory.GetPath().CStr()) == 0);
#else
                REQUIRE(mkdir(directory.Get("Asset").CStr(), 0755) == 0);
                REQUIRE(mkdir(directory.Get("Asset/Script").CStr(), 0755) == 0);
                REQUIRE(getcwd(current, sizeof(current)) != nullptr);
                REQUIRE(chdir(directory.GetPath().CStr()) == 0);
#endif
                previous = current;
            }

            ~TemporaryWorkingDirectory()
            {
#if defined(BIBIM_PLATFORM_WINDOWS)
                CHECK(_chdir(previous.CStr()) == 0);
#else
                CHECK(chdir(previous.CStr()) == 0);
#endif
            }

        private:
            TemporaryDirectory directory;
            String previous;
    };

    // A script asset as the asset tools write it: total size, 32-bit Lua
    // bytecode size, text size, the bytecode, then the source text XORed
    // with 0xA8.
    void WriteScriptAsset(const char* name, const char* byteCode, const char* text)
    {
        const int byteCodeSize = static_cast<int>(std::strlen(byteCode));
        const int textSize = static_cast<int>(std::strlen(text));

        FileStreamPtr stream = new FileStream(name, FileStream::WriteOnly);
        REQUIRE(stream->CanWrite());
        BinaryWriter writer(stream);
        writer.Write(static_cast<int>(sizeof(int) * 2 + byteCodeSize + textSize));
        writer.Write(byteCodeSize);
        writer.Write(textSize);
        stream->Write(byteCode, byteCodeSize);
        for (int i = 0; i < textSize; i++)
        {
            const char c = static_cast<char>(text[i] ^ 0xA8);
            stream->Write(&c, 1);
        }
    }

    lua_Integer GetGlobalInteger(lua_State* L, const char* name)
    {
        lua_getglobal(L, name);
        const lua_Integer value = lua_isnumber(L, -1) ? lua_tointeger(L, -1) : -1;
        lua_pop(L, 1);
        return value;
    }

    String GetGlobalString(lua_State* L, const char* name)
    {
        lua_getglobal(L, name);
        const String value = lua_isstring(L, -1) ? String(lua_tostring(L, -1)) : String("(not a string)");
        lua_pop(L, 1);
        return value;
    }
}

TEST_CASE("StandardGame Lua runs the text source of a script asset on 64-bit builds")
{
    REQUIRE(sizeof(void*) == 8);
#if defined(BIBIM_USE_SDL3)
    OffscreenVideo video;
#endif
    TemporaryWorkingDirectory directory;
    WriteScriptAsset("Asset/Script/LoadTest.ab", "\x1bLuaR not real bytecode", "LoadTestValue = 6 * 7");

    TestGame game;
    game.GetLua()->Load("Asset/Script/LoadTest");
    CHECK(GetGlobalInteger(game.GetLua()->GetState(), "LoadTestValue") == 42);
}

TEST_CASE("StandardGame Lua sees the platform name as PLATFORM")
{
#if defined(BIBIM_USE_SDL3)
    OffscreenVideo video;
#endif
    TemporaryWorkingDirectory directory;

    TestGame game;
#if defined(BIBIM_PLATFORM_WINDOWS)
    CHECK(GetGlobalString(game.GetLua()->GetState(), "PLATFORM") == "Windows");
#elif defined(BIBIM_PLATFORM_MACOS)
    CHECK(GetGlobalString(game.GetLua()->GetState(), "PLATFORM") == "macOS");
#else
    CHECK(GetGlobalString(game.GetLua()->GetState(), "PLATFORM") == "Linux");
#endif
}
