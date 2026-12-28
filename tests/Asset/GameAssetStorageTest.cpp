// Unix only: there RunLoadingTasks runs the queue; Windows loads on a thread.
#include <Bibim/Config.h>
#if (defined(BIBIM_PLATFORM_UNIX))

#include <Bibim/AssetStreamReader.h>
#include <Bibim/BinaryWriter.h>
#include <Bibim/FileAssetProvider.h>
#include <Bibim/FileStream.h>
#include <Bibim/GameAsset.h>
#include <Bibim/GameAssetFactory.h>
#include <Bibim/GameAssetStorage.h>
#include <Bibim/GameModuleTree.h>
#include <doctest.h>
#include "Common/TemporaryDirectory.h"

using namespace Bibim;

namespace
{
    const int TestAssetID = BBMakeFOURCC('T', 'S', 'T', 'A');

    class TestAsset : public GameAsset
    {
        public:
            explicit TestAsset(int value)
                : value(value)
            {
            }

            const int value;
    };

    GameAsset* CreateTestAsset(GameAsset::StreamReader& reader, GameAsset* /*existingInstance*/)
    {
        return new TestAsset(reader.ReadInt());
    }

    bool AddFactoryEntry()
    {
        GameAssetFactory::AddEntry(TestAssetID, &CreateTestAsset);
        GameAssetFactory::SortEntries();
        return true;
    }

    class AssetDirectory : public TemporaryDirectory
    {
        public:
            AssetDirectory()
                : path(GetPath())
            {
                static const bool added = AddFactoryEntry();
                (void)added;

                FileStreamPtr stream = new FileStream(Get("Thing.ab"), FileStream::WriteOnly);
                REQUIRE(stream->CanWrite());
                BinaryWriter writer(stream);
                writer.Write(TestAssetID);
                writer.Write(42);
            }

            String path;
    };
}

TEST_CASE("GameAssetStorage loads a preloaded asset when it runs the loading tasks")
{
    AssetDirectory directory;
    GameModuleTree modules;
    GameAssetStorage storage(&modules);
    FileAssetProvider provider(&storage, directory.path);

    REQUIRE(storage.Preload("Thing"));
    CHECK(storage.Load("Thing") == nullptr);

    storage.RunLoadingTasks();
    TestAsset* asset = static_cast<TestAsset*>(storage.Load("Thing"));
    REQUIRE(asset != nullptr);
    CHECK(asset->value == 42);
}

TEST_CASE("GameAssetStorage drops queued preloads when it is reset")
{
    AssetDirectory directory;
    GameModuleTree modules;
    GameAssetStorage storage(&modules);
    FileAssetProvider provider(&storage, directory.path);

    REQUIRE(storage.Preload("Thing"));
    storage.Reset();
    storage.RunLoadingTasks();

    CHECK(storage.GetAssets().empty());
    CHECK(storage.Load("Thing") != nullptr);
}

#endif
