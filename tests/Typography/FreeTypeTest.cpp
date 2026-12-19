#include <Bibim/StandardGame.EmbeddedFont.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include FT_XFREE86_H
#include <cstring>
#include <doctest.h>

// FontCache's FT_Get_Glyph copies a space's empty outline; FT_Outline_Copy
// then passes null arrays to memcpy with a size of 0 (UBSan nonnull-attribute).
TEST_CASE("FreeType copies an outline with no points")
{
    FT_Library library = nullptr;
    REQUIRE(FT_Init_FreeType(&library) == 0);

    FT_Outline source;
    FT_Outline target;
    REQUIRE(FT_Outline_New(library, 0, 0, &source) == 0);
    REQUIRE(FT_Outline_New(library, 0, 0, &target) == 0);
    CHECK(FT_Outline_Copy(&source, &target) == 0);

    FT_Outline_Done(library, &target);
    FT_Outline_Done(library, &source);
    FT_Done_FreeType(library);
}

// The Dashboard's embedded font is a Windows FNT font; see freetype-all.c for the WebAssembly trap.
TEST_CASE("FreeType opens the embedded Windows FNT font")
{
    FT_Library library = nullptr;
    REQUIRE(FT_Init_FreeType(&library) == 0);

    FT_Face face = nullptr;
    REQUIRE(FT_New_Memory_Face(library, Bibim::EMBEDDED_FONT_DATA, sizeof(Bibim::EMBEDDED_FONT_DATA), 0, &face) == 0);
    const char* format = FT_Get_X11_Font_Format(face);
    REQUIRE(format != nullptr);
    CHECK(std::strcmp(format, "Windows FNT") == 0);
    CHECK(FT_Get_Char_Index(face, 'A') != 0);
    CHECK(FT_Load_Char(face, 'A', FT_LOAD_RENDER) == 0);

    FT_Done_Face(face);
    FT_Done_FreeType(library);
}
