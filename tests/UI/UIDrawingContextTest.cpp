// Runs with the StandardGame tests: drawing needs a GL context, Startup::All()
// and shader assets.
#include <Bibim/BinaryWriter.h>
#include <Bibim/Color.h>
#include <Bibim/DynamicTexture2D.h>
#include <Bibim/FileAssetProvider.h>
#include <Bibim/FileStream.h>
#include <Bibim/GameAssetStorage.h>
#include <Bibim/GameFramework.h>
#include <Bibim/GameModuleNode.h>
#include <Bibim/GameModuleTree.h>
#include <Bibim/GLES2.h>
#include <Bibim/GraphicsDevice.h>
#include <Bibim/Math.h>
#include <Bibim/Matrix4.h>
#include <Bibim/Rect.h>
#include <Bibim/ShaderEffect.h>
#include <Bibim/UIDrawingContext.h>
#include <Bibim/UIRenderer.h>
#include <doctest.h>
#include <cstring>
#include <string>
#include <vector>
#include "Common/TemporaryDirectory.h"
#include "Platform/OffscreenVideo.h"

using namespace Bibim;

namespace
{
    const int Width = 64;
    const int Height = 48;

    void WriteShaderAsset(const String& path, bool textured)
    {
        const std::string vertexShader =
            "uniform mat4 MVP;\n"
            "attribute vec3 Position;\n"
            "attribute vec4 Color;\n"
            "attribute vec2 TexCoord1;\n"
            "varying vec4 color;\n"
            "varying vec2 texCoord;\n"
            "void main()\n"
            "{\n"
            "    gl_Position = MVP * vec4(Position, 1.0);\n"
            "    color = Color.bgra / 255.0;\n"
            "    texCoord = TexCoord1;\n"
            "}\n";
        const std::string fragmentShader = std::string(
            "precision highp float;\n"
            "uniform sampler2D MainSampler;\n"
            "varying vec4 color;\n"
            "varying vec2 texCoord;\n") +
            (textured ? "void main() { gl_FragColor = texture2D(MainSampler, texCoord) * color; }\n"
                      : "void main() { gl_FragColor = color; }\n");
        const std::string code = vertexShader + "\n" + fragmentShader;

        FileStreamPtr stream = new FileStream(path, FileStream::WriteOnly);
        REQUIRE(stream->CanWrite());
        BinaryWriter writer(stream);
        writer.Write(static_cast<int>(ShaderEffect::ClassID));
        writer.Write(0);
        writer.Write(static_cast<int>(vertexShader.size()));
        writer.Write(static_cast<int>(code.size()));
        stream->Write(code.data(), static_cast<int>(code.size()));
    }

    class DrawingGame : public GameFramework
    {
        public:
            DrawingGame()
                : GameFramework(Width, Height)
            {
                WriteShaderAsset(directory.Get("OGL_NORM_A.ab"), false);
                WriteShaderAsset(directory.Get("OGL_NORM_B.ab"), true);

                Initialize();
                REQUIRE(GetGraphicsDevice()->GetViewportSize() == Point2(Width, Height));
                GameAssetStorage* storage = new GameAssetStorage(GetModules());
                GetModules()->GetRoot()->AttachChild(storage)->AttachChild(
                    new FileAssetProvider(storage, directory.GetPath()));
                renderer = new UIRenderer(GetGraphicsDevice(), storage, "");
                GetModules()->GetRoot()->AttachChild(renderer);
            }

            // Returns rows of RGBA pixels, top row first.
            template <typename F> std::vector<unsigned int> Render(F draw)
            {
                GetGraphicsDevice()->BeginDraw();
                GetGraphicsDevice()->SetScissorRect();
                GetGraphicsDevice()->Clear(Color(0, 0, 0, 255));
                UIDrawingContext context(renderer);
                renderer->Begin();
                renderer->Setup(Matrix4::Identity);
                draw(context);
                renderer->End();

                std::vector<unsigned int> flipped(Width * Height);
                glReadPixels(0, 0, Width, Height, GL_RGBA, GL_UNSIGNED_BYTE, &flipped[0]);
                CHECK(glGetError() == GL_NO_ERROR);
                GetGraphicsDevice()->EndDraw();

                std::vector<unsigned int> pixels;
                for (int y = Height - 1; y >= 0; y--)
                    pixels.insert(pixels.end(), flipped.begin() + y * Width, flipped.begin() + (y + 1) * Width);
                return pixels;
            }

            using GameFramework::GetGraphicsDevice;

        private:
            TemporaryDirectory directory;
            UIRenderer* renderer;
    };

    Rect GetDrawnBounds(const std::vector<unsigned int>& pixels)
    {
        int left = Width, top = Height, right = 0, bottom = 0;
        for (int y = 0; y < Height; y++)
        {
            for (int x = 0; x < Width; x++)
            {
                if ((pixels[y * Width + x] & 0x00FFFFFF) != 0)
                {
                    left = Math::Min(left, x);
                    top = Math::Min(top, y);
                    right = Math::Max(right, x + 1);
                    bottom = Math::Max(bottom, y + 1);
                }
            }
        }
        return Rect(left, top, right - left, bottom - top);
    }
}

TEST_CASE("StandardGame UIDrawingContext::FillRect covers exactly the pixels of the rectangle")
{
    OffscreenVideo video;
    DrawingGame game;
    const std::vector<unsigned int> pixels = game.Render([](UIDrawingContext& context)
    {
        context.FillRect(RectF(10.0f, 5.0f, 20.0f, 30.0f), Color(255, 255, 255));
    });
    CHECK(GetDrawnBounds(pixels) == Rect(10, 5, 20, 30));
}

TEST_CASE("StandardGame UIDrawingContext draws an unscaled texture texel for pixel")
{
    OffscreenVideo video;
    DrawingGame game;

    const int size = 16;
    std::vector<unsigned int> texels(size * size);
    for (int i = 0; i < size * size; i++)
        texels[i] = 0xFF000001u | static_cast<unsigned int>(i) << 8 | ((i * 7) & 0xFF) << 16;

    DynamicTexture2DPtr texture = new DynamicTexture2D(game.GetGraphicsDevice(), size, size, Texture2D::A8R8G8B8Pixels);
    {
        DynamicTexture2D::LockedInfo locked;
        REQUIRE(texture->Lock(locked));
        for (int y = 0; y < size; y++)
        {
            std::memcpy(static_cast<char*>(locked.GetBuffer()) + y * locked.GetPitch(), &texels[y * size],
                        size * sizeof(texels[0]));
        }
    }

    const std::vector<unsigned int> pixels = game.Render([&](UIDrawingContext& context)
    {
        context.DrawUnclipped(Vector2(7.0f, 9.0f), texture);
    });
    CHECK(GetDrawnBounds(pixels) == Rect(7, 9, size, size));

    int differences = 0;
    for (int y = 0; y < size; y++)
    {
        for (int x = 0; x < size; x++)
        {
            if (pixels[(y + 9) * Width + x + 7] != texels[y * size + x])
                differences++;
        }
    }
    CHECK(differences == 0);
}

TEST_CASE("StandardGame UIDrawingContext::DrawRect draws a one pixel wide outline")
{
    OffscreenVideo video;
    DrawingGame game;
    const std::vector<unsigned int> pixels = game.Render([](UIDrawingContext& context)
    {
        context.DrawRect(RectF(10.0f, 5.0f, 20.0f, 30.0f), Color(255, 255, 255));
    });
    CHECK(GetDrawnBounds(pixels) == Rect(10, 5, 21, 31));
    int drawn = 0;
    for (unsigned int pixel : pixels)
        drawn += (pixel & 0x00FFFFFF) != 0;
    CHECK(drawn == 2 * (21 + 31) - 4);
}
