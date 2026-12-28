// The loading thread and the main thread share GameAssetStorage on Windows.
#include <Bibim/Config.h>
#include <Bibim/AssetLoadingTask.h>
#include <Bibim/AssetProvider.h>
#include <Bibim/GameAsset.h>
#include <Bibim/GameAssetStorage.h>
#include <doctest.h>
#include <thread>

using namespace Bibim;

namespace
{
    const int NameCount = 16;
    const int Repeats = 20000;

    class TestAsset : public GameAsset
    {
    };

    class TestPreloadingTask : public AssetPreloadingTask
    {
        public:
            TestPreloadingTask(const String& name, GameAssetStorage* storage)
                : AssetPreloadingTask(name, storage)
            {
            }

            virtual void Execute()
            {
                Register(new TestAsset());
            }
    };

    class TestProvider : public AssetProvider
    {
        public:
            explicit TestProvider(GameAssetStorage* storage)
                : AssetProvider(storage)
            {
            }

            virtual Stream* Open(const String& /*name*/) { return nullptr; }
            virtual GameAsset* Load(const String& /*name*/) { return new TestAsset(); }
            virtual bool Restore(const String& /*name*/, GameAsset* /*asset*/) { return false; }

            virtual bool Preload(const String& name)
            {
                Add(new TestPreloadingTask(name, GetStorage()));
                return true;
            }
    };

    String GetName(int index)
    {
        return String::CFormat("Asset%d", index % NameCount);
    }
}

TEST_CASE("GameAssetStorage can be used from two threads")
{
    GameAssetStorage storage;
    TestProvider provider(&storage);

    std::thread loader([&storage]
    {
        for (int i = 0; i < Repeats; i++)
        {
            storage.Load(GetName(i));
            TestPreloadingTask(GetName(i * 3), &storage).Execute();
        }
    });

    for (int i = 0; i < Repeats; i++)
    {
        const String name = GetName(i * 7);
        storage.Preload(name);
        storage.Store(name, new TestAsset());
        storage.FindName(nullptr);
        storage.CollectGarbage();
    }

    loader.join();
    storage.Reset();
    CHECK(storage.GetAssets().empty());
}
