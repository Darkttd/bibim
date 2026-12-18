// Tests for SystemLogger, which writes to the debugger output on Windows and
// to stderr in the same format on Linux and macOS.
#include <Bibim/Config.h>
#include <Bibim/SystemLogger.h>
#include <doctest.h>
#include <cstdio>
#include <cstring>
#include <string>
#if defined(BIBIM_PLATFORM_WINDOWS)
#   include <windows.h>
#else
#   include <unistd.h>
#endif

using namespace Bibim;

namespace
{
#if defined(BIBIM_PLATFORM_WINDOWS)
    // Reads OutputDebugString as a debug output viewer does: each call waits
    // for DBWIN_BUFFER_READY, copies the process id and the text into the
    // DBWIN_BUFFER mapping and signals DBWIN_DATA_READY.
    class DebugOutputReader
    {
        public:
            DebugOutputReader()
                : bufferReady(nullptr), dataReady(nullptr), stop(nullptr), mapping(nullptr), thread(nullptr),
                  buffer(nullptr)
            {
                bufferReady = ::CreateEventA(nullptr, FALSE, FALSE, "DBWIN_BUFFER_READY");
                const bool taken = ::GetLastError() == ERROR_ALREADY_EXISTS;
                dataReady = ::CreateEventA(nullptr, FALSE, FALSE, "DBWIN_DATA_READY");
                stop = ::CreateEventA(nullptr, FALSE, FALSE, nullptr);
                mapping = ::CreateFileMappingA(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 4096, "DBWIN_BUFFER");
                if (mapping)
                    buffer = static_cast<const char*>(::MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 4096));
                if (!taken && bufferReady && dataReady && stop && buffer)
                    thread = ::CreateThread(nullptr, 0, &DebugOutputReader::Read, this, 0, nullptr);
            }

            ~DebugOutputReader()
            {
                Finish();
                if (buffer)
                    ::UnmapViewOfFile(buffer);
                for (HANDLE handle : { mapping, stop, dataReady, bufferReady })
                {
                    if (handle)
                        ::CloseHandle(handle);
                }
            }

            bool IsReading() const
            {
                return thread != nullptr;
            }

            // The last output is not lost: WaitForMultipleObjects returns the
            // lowest signalled index, DBWIN_DATA_READY, before stop.
            std::string Finish()
            {
                if (thread)
                {
                    ::SetEvent(stop);
                    ::WaitForSingleObject(thread, INFINITE);
                    ::CloseHandle(thread);
                    thread = nullptr;
                }
                return text;
            }

        private:
            static DWORD WINAPI Read(void* parameter)
            {
                DebugOutputReader* reader = static_cast<DebugOutputReader*>(parameter);
                const HANDLE events[] = { reader->dataReady, reader->stop };
                const DWORD process = ::GetCurrentProcessId();
                for (;;)
                {
                    ::SetEvent(reader->bufferReady);
                    if (::WaitForMultipleObjects(2, events, FALSE, INFINITE) != WAIT_OBJECT_0)
                        return 0;
                    // Other processes in the session write here too.
                    DWORD writer;
                    std::memcpy(&writer, reader->buffer, sizeof(writer));
                    if (writer == process)
                        reader->text += reader->buffer + sizeof(DWORD);
                }
            }

            HANDLE bufferReady;
            HANDLE dataReady;
            HANDLE stop;
            HANDLE mapping;
            HANDLE thread;
            const char* buffer;
            std::string text;
    };

    template <typename F> std::string CaptureOutput(F write)
    {
        DebugOutputReader reader;
        REQUIRE_MESSAGE(reader.IsReading(), "cannot read the debug output; is another program reading it?");
        write();
        return reader.Finish();
    }
#else
    template <typename F> std::string CaptureOutput(F write)
    {
        std::fflush(stderr);
        const int saved = dup(STDERR_FILENO);
        FILE* capture = std::tmpfile();
        REQUIRE(capture != nullptr);
        dup2(fileno(capture), STDERR_FILENO);

        write();

        std::fflush(stderr);
        dup2(saved, STDERR_FILENO);
        close(saved);

        std::string text;
        std::rewind(capture);
        for (int c = std::fgetc(capture); c != EOF; c = std::fgetc(capture))
            text += static_cast<char>(c);
        std::fclose(capture);
        return text;
    }
#endif
}

TEST_CASE("SystemLogger writes each level with the logger name")
{
    SystemLogger logger("Game");
    const std::string text = CaptureOutput([&logger]()
    {
        logger.Error("Asset", "missing");
        logger.Warning("Asset", "slow");
        logger.Information("Asset", "loaded");
    });
    CHECK(text == "(Game) <ERROR> [Asset] missing\n"
                  "(Game) <WARN>  [Asset] slow\n"
                  "(Game) <INFO>  [Asset] loaded\n");
}

TEST_CASE("SystemLogger leaves out the brackets when there is no category")
{
    SystemLogger logger("Game");
    const std::string text = CaptureOutput([&logger]()
    {
        logger.Information(nullptr, "started");
    });
    CHECK(text == "(Game) <INFO>  started\n");
}
