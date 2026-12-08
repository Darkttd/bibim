#include <doctest.h>

#include <string>

extern "C"
{
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
}

namespace
{
    int LoadAndRun(lua_State* L, const char* script)
    {
        const int result = luaL_dostring(L, script);
        if (result != LUA_OK)
        {
            MESSAGE(std::string(lua_tostring(L, -1)));
            lua_pop(L, 1);
        }
        return result;
    }
}

// The bundled lexer accepts bytes 0x80-0xFF in identifiers (UTF-8 names). It used to treat the end of
// the stream (EOZ, -1) as such a byte too, so a chunk ending with a name or a keyword failed to load.
TEST_CASE("Lua chunk may end with a name or a keyword without a newline")
{
    lua_State* L = luaL_newstate();
    REQUIRE(L != nullptr);
    luaL_openlibs(L);

    CHECK(LoadAndRun(L, "x = 1\nif x then x = 2 end") == LUA_OK);
    CHECK(LoadAndRun(L, "return x") == LUA_OK);
    CHECK(lua_tointeger(L, -1) == 2);
    lua_pop(L, 1);

    lua_close(L);
}

TEST_CASE("Lua names may contain UTF-8 bytes")
{
    lua_State* L = luaL_newstate();
    REQUIRE(L != nullptr);
    luaL_openlibs(L);

    // "\xEA\xB0\x92" is a UTF-8 Hangul syllable; the chunk also ends with that name.
    CHECK(LoadAndRun(L, "local \xEA\xB0\x92 = 3\nreturn \xEA\xB0\x92") == LUA_OK);
    CHECK(lua_tointeger(L, -1) == 3);

    lua_close(L);
}
