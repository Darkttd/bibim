// Tests for MPQ, MPQStream and MPQAssetProvider on archives that each case
// creates with StormLib.
#include <Bibim/Config.h>
#include <Bibim/MPQ.h>
#include <Bibim/MPQAssetProvider.h>
#include <Bibim/MPQStream.h>
#include <Bibim/String.h>
#include <StormLib.h>
#include <doctest.h>
#include <cstring>
#include "Common/TemporaryDirectory.h"

using namespace Bibim;

namespace
{
    const char Contents[] = "Hello, MPQ archive!";
    const int ContentsLength = sizeof(Contents) - 1;

    class TemporaryArchive
    {
        public:
            TemporaryArchive()
                : path(directory.Get("Test.mpq"))
            {
                HANDLE archive = nullptr;
                REQUIRE(SFileCreateArchive(path.CStr(), MPQ_CREATE_ARCHIVE_V1, 16, &archive));
                AddFile(archive, "Data\\Hello.ab");
                AddFile(archive, "Readme.txt");
                REQUIRE(SFileCloseArchive(archive));
            }

            TemporaryDirectory directory;
            String path;

        private:
            static void AddFile(HANDLE archive, const char* name)
            {
                HANDLE file = nullptr;
                REQUIRE(SFileCreateFile(archive, name, 0, ContentsLength, 0, MPQ_FILE_COMPRESS, &file));
                REQUIRE(SFileWriteFile(file, Contents, ContentsLength, MPQ_COMPRESSION_ZLIB));
                REQUIRE(SFileFinishFile(file));
            }
    };

    String ReadAll(Stream* stream)
    {
        char buffer[64] = { 0 };
        const int read = stream->Read(buffer, sizeof(buffer) - 1);
        return String(buffer, 0, read);
    }
}

TEST_CASE("MPQ opens an archive and finds its files")
{
    TemporaryArchive archive;
    MPQPtr mpq = new MPQ(archive.path);
    REQUIRE(mpq->GetHandle() != nullptr);

    CHECK(mpq->Has("Readme.txt"));
    CHECK(mpq->Has("Data\\Hello.ab"));
    CHECK(mpq->Has("data/hello.ab"));
    CHECK_FALSE(mpq->Has("Missing.txt"));

    mpq->Close();
    CHECK(mpq->GetHandle() == nullptr);
    CHECK_FALSE(mpq->Has("Readme.txt"));
}

TEST_CASE("MPQ has no handle when the archive does not exist")
{
    TemporaryArchive archive;
    MPQPtr mpq = new MPQ(archive.directory.Get("Missing.mpq"));
    CHECK(mpq->GetHandle() == nullptr);
    CHECK_FALSE(mpq->Has("Readme.txt"));
}

TEST_CASE("MPQStream reads and seeks a file in the archive")
{
    TemporaryArchive archive;
    MPQPtr mpq = new MPQ(archive.path);
    MPQStream stream(mpq, "Readme.txt");

    CHECK(stream.CanRead());
    CHECK_FALSE(stream.CanWrite());
    CHECK(stream.GetLength() == ContentsLength);

    char buffer[8] = { 0 };
    CHECK(stream.Read(buffer, 5) == 5);
    CHECK(std::memcmp(buffer, "Hello", 5) == 0);
    CHECK(stream.GetPosition() == 5);

    CHECK(stream.Seek(2, Stream::FromCurrent) == 7);
    CHECK(stream.Read(buffer, 3) == 3);
    CHECK(std::memcmp(buffer, "MPQ", 3) == 0);

    CHECK(stream.Seek(-8, Stream::FromEnd) == ContentsLength - 8);
    CHECK(stream.Read(buffer, 8) == 8);
    CHECK(std::memcmp(buffer, "archive!", 8) == 0);
    CHECK(stream.Read(buffer, 8) == 0);

    CHECK(stream.Seek(0, Stream::FromBegin) == 0);
    CHECK(ReadAll(&stream) == Contents);
}

TEST_CASE("MPQStream opens a file named with slashes")
{
    TemporaryArchive archive;
    MPQPtr mpq = new MPQ(archive.path);
    MPQStream stream(mpq, "Data/Hello.ab");
    CHECK(ReadAll(&stream) == Contents);
}

TEST_CASE("MPQStream reads nothing from a file that is not in the archive")
{
    TemporaryArchive archive;
    MPQPtr mpq = new MPQ(archive.path);
    MPQStream stream(mpq, "Missing.txt");

    char buffer[8] = { 0 };
    CHECK(stream.Read(buffer, sizeof(buffer)) == 0);
    CHECK(stream.GetLength() == 0);
}

TEST_CASE("MPQAssetProvider opens <name>.ab from its archive")
{
    TemporaryArchive archive;
    MPQAssetProvider provider;
    provider.SetMPQ(new MPQ(archive.path));

    StreamPtr stream = provider.Open("Data\\Hello");
    REQUIRE(stream != nullptr);
    CHECK(ReadAll(stream) == Contents);

    StreamPtr slashed = provider.Open("Data/Hello");
    CHECK(slashed != nullptr);
    StreamPtr missing = provider.Open("Data\\Missing");
    CHECK(missing == nullptr);
}

TEST_CASE("StormLib signs an archive with the weak signature a 64-bit Linux build makes")
{
    // A MinGW build once wrote zeros here and still verified them.
    const unsigned char expected[] =
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xd2, 0x7f, 0x06, 0x2c, 0xcd, 0xba, 0x24, 0x07,
        0x9d, 0x8c, 0x50, 0x91, 0xd8, 0x7d, 0xfe, 0xa6, 0xeb, 0xae, 0x20, 0xf5, 0xfd, 0x10, 0x6c, 0x62,
        0xc0, 0x3b, 0x06, 0x38, 0x3e, 0x38, 0x89, 0x19, 0xcd, 0xb8, 0xdd, 0xfe, 0x63, 0x45, 0xc0, 0x23,
        0xa4, 0xe3, 0x72, 0xcd, 0xe3, 0xc0, 0x85, 0xd3, 0x5b, 0x7f, 0x42, 0xcb, 0x6e, 0xd9, 0x71, 0xe5,
        0xd3, 0x7f, 0x1e, 0xf3, 0x78, 0xc6, 0x81, 0x09,
    };

    TemporaryArchive archive;
    HANDLE handle = nullptr;
    REQUIRE(SFileOpenArchive(archive.path.CStr(), 0, 0, &handle));
    REQUIRE(SFileSignArchive(handle, SIGNATURE_TYPE_WEAK));
    REQUIRE(SFileCloseArchive(handle));

    REQUIRE(SFileOpenArchive(archive.path.CStr(), 0, STREAM_FLAG_READ_ONLY, &handle));
    CHECK(SFileVerifyArchive(handle) == ERROR_WEAK_SIGNATURE_OK);
    HANDLE file = nullptr;
    REQUIRE(SFileOpenFileEx(handle, SIGNATURE_NAME, 0, &file));
    unsigned char signature[sizeof(expected) + 1] = { 0 };
    DWORD read = 0;
    SFileReadFile(file, signature, sizeof(signature), &read, nullptr);
    CHECK(read == sizeof(expected));
    CHECK(std::memcmp(signature, expected, sizeof(expected)) == 0);
    SFileCloseFile(file);
    REQUIRE(SFileCloseArchive(handle));
}
