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
#include <Bibim/MPQ.h>
#include <Bibim/MPQAssetProvider.h>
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
            GameAssetPtr used;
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

                WriteAsset("Thing.ab");
            }

            void WriteAsset(const char* filename)
            {
                FileStreamPtr stream = new FileStream(Get(filename), FileStream::WriteOnly);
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

TEST_CASE("GameAssetStorage loads an asset again after its preload failed")
{
    AssetDirectory directory;
    GameModuleTree modules;
    GameAssetStorage storage(&modules);
    FileAssetProvider provider(&storage, directory.path);

    REQUIRE(storage.Preload("Late"));
    storage.RunLoadingTasks();
    CHECK(storage.Load("Late") == nullptr);

    directory.WriteAsset("Late.ab");
    CHECK(storage.Load("Late") != nullptr);
}

TEST_CASE("GameAssetStorage preloads an asset again after its preload failed")
{
    AssetDirectory directory;
    GameModuleTree modules;
    GameAssetStorage storage(&modules);
    FileAssetProvider provider(&storage, directory.path);

    REQUIRE(storage.Preload("Late"));
    storage.RunLoadingTasks();

    directory.WriteAsset("Late.ab");
    REQUIRE(storage.Preload("Late"));
    storage.RunLoadingTasks();
    CHECK(storage.Load("Late") != nullptr);
}

TEST_CASE("GameAssetStorage loads an asset again after its preload from an MPQ failed")
{
    AssetDirectory directory;
    GameModuleTree modules;
    GameAssetStorage storage(&modules);
    MPQPtr mpq = new MPQ(directory.Get("Missing.mpq"));
    MPQAssetProvider mpqProvider(&storage, mpq);

    REQUIRE(storage.Preload("Thing"));
    storage.RunLoadingTasks();
    CHECK(storage.Load("Thing") == nullptr);

    FileAssetProvider fileProvider(&storage, directory.path);
    CHECK(storage.Load("Thing") != nullptr);
}

TEST_CASE("GameAssetStorage keeps an asset stored before its preload fails")
{
    AssetDirectory directory;
    GameModuleTree modules;
    GameAssetStorage storage(&modules);
    FileAssetProvider provider(&storage, directory.path);

    REQUIRE(storage.Preload("Late"));
    GameAssetPtr asset = new TestAsset(7);
    storage.Store("Late", asset);
    storage.RunLoadingTasks();
    CHECK(storage.Load("Late") == asset);
}

TEST_CASE("GameAssetStorage accepts a preloaded asset after its entry was collected")
{
    AssetDirectory directory;
    GameModuleTree modules;
    GameAssetStorage storage(&modules);
    FileAssetProvider provider(&storage, directory.path);

    REQUIRE(storage.Preload("Thing"));
    storage.Store("Thing", new TestAsset(7));
    storage.CollectGarbage();
    REQUIRE(storage.GetAssets().empty());

    storage.RunLoadingTasks();
    TestAsset* asset = static_cast<TestAsset*>(storage.Load("Thing"));
    REQUIRE(asset != nullptr);
    CHECK(asset->value == 42);
}

TEST_CASE("GameAssetStorage collects an asset together with the assets it uses")
{
    GameModuleTree modules;
    GameAssetStorage storage(&modules);

    // The table is scanned by name, so one pass cannot collect all three.
    TestAsset* a = new TestAsset(1);
    storage.Store("A", a);
    TestAsset* c = new TestAsset(3);
    storage.Store("C", c);
    c->used = a;
    TestAsset* b = new TestAsset(2);
    storage.Store("B", b);
    b->used = c;

    storage.CollectGarbage();
    CHECK(storage.GetAssets().empty());
}

TEST_CASE("GameAssetStorage forgets a preload that no provider accepts")
{
    GameModuleTree modules;
    GameAssetStorage storage(&modules);

    CHECK_FALSE(storage.Preload("Thing"));
    CHECK(storage.GetAssets().empty());
}

#endif
