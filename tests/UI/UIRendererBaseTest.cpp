#include <Bibim/Config.h>
#include <Bibim/UIRendererBase.h>
#include <doctest.h>
#include <new>

using namespace Bibim;

namespace
{
    class TestRenderer : public UIRendererBase
    {
        public:
            TestRenderer()
                : UIRendererBase(0),
                  blendModeChanges(0)
            {
            }

            int blendModeChanges;

        protected:
            virtual Vertex* LockVB(int /*size*/) { return nullptr; }
            virtual void UnlockVB() { }
            virtual void DrawQuads(Texture2D* /*texture*/, Texture2D* /*mask*/,
                                   int /*vertexStart*/, int /*numberOfVertices*/, int /*numberOfQuads*/) { }
            virtual void OnCreateQuadsCache(int /*vbSize*/, int /*numberOfIndices*/) { }
            virtual void OnEffectBegan(PixelMode /*mode*/, ShaderEffect* /*effect*/) { }
            virtual void OnEffectEnded(PixelMode /*mode*/, ShaderEffect* /*effect*/) { }
            virtual void OnTransformChanged(const Matrix4& /*newValue*/) { }
            virtual void OnBlendModeChanged(BlendMode /*newValue*/) { blendModeChanges++; }
    };
}

TEST_CASE("UIRendererBase starts with normal blending")
{
    // Fill with garbage so the test does not rely on zeroed memory.
    // volatile: GCC drops a plain memset before construction.
    alignas(TestRenderer) unsigned char storage[sizeof(TestRenderer)];
    volatile unsigned char* bytes = storage;
    for (size_t i = 0; i < sizeof(storage); i++)
        bytes[i] = 0xbe;
    TestRenderer* renderer = new (storage) TestRenderer();

    CHECK(renderer->Setup(NormalBlend) == NormalBlend);
    CHECK(renderer->blendModeChanges == 0);

    CHECK(renderer->Setup(AdditiveBlend) == NormalBlend);
    CHECK(renderer->blendModeChanges == 1);

    renderer->~TestRenderer();
}
