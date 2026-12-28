#include <Bibim/Config.h>
#include <Bibim/AssetStreamReader.h>
#include <Bibim/GameAsset.h>
#include <Bibim/GameAssetFactory.h>
#include <Bibim/GameAssetStorage.h>
#include <Bibim/GameModuleTree.h>
#include <Bibim/MemoryStream.h>
#include <doctest.h>
#include <climits>

using namespace Bibim;

namespace
{
    // The factory is shared by all tests, so these stay away from real FourCC IDs.
    const int LowID = INT_MIN + 10;
    const int HighID = INT_MAX - 10;

    class TestAsset : public GameAsset
    {
        public:
            explicit TestAsset(int id)
                : id(id)
            {
            }

            const int id;
    };

    template <int ID> GameAsset* CreateTestAsset(GameAsset::StreamReader& /*reader*/, GameAsset* /*existingInstance*/)
    {
        return new TestAsset(ID);
    }

    bool AddFactoryEntries()
    {
        GameAssetFactory::AddEntry(HighID, &CreateTestAsset<HighID>);
        GameAssetFactory::AddEntry(LowID, &CreateTestAsset<LowID>);
        GameAssetFactory::AddEntry(LowID + 2, &CreateTestAsset<LowID + 2>);
        GameAssetFactory::SortEntries();
        return true;
    }

    GameAssetPtr Create(int id)
    {
        static const bool added = AddFactoryEntries();
        (void)added;

        GameModuleTree modules;
        GameAssetStorage storage(&modules);
        StreamPtr stream = MemoryStream::NewReadableStream(reinterpret_cast<const byte*>(&id), sizeof(id));
        AssetStreamReader reader("Test", stream, &storage);
        return GameAssetFactory::Create(reader);
    }

    int GetCreatedID(int id)
    {
        GameAssetPtr asset = Create(id);
        REQUIRE(asset != nullptr);
        return static_cast<TestAsset*>(static_cast<GameAsset*>(asset))->id;
    }
}

TEST_CASE("GameAssetFactory creates assets of registered classes")
{
    CHECK(GetCreatedID(LowID) == LowID);
    CHECK(GetCreatedID(LowID + 2) == LowID + 2);
    CHECK(GetCreatedID(HighID) == HighID);
}

TEST_CASE("GameAssetFactory creates nothing for an unknown class")
{
    CHECK(Create(LowID - 1) == nullptr);
    CHECK(Create(LowID + 1) == nullptr);
    CHECK(Create(HighID - 1) == nullptr);
    CHECK(Create(HighID + 1) == nullptr);
}
