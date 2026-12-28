# Unit tests for the engine core. Run them with `ctest` from the build directory.
add_executable(BibimTests
    main.cpp
    Animation/EaseTest.cpp
    Animation/EasingCurveTest.cpp
    Animation/EvalTest.cpp
    Animation/SequenceTest.cpp
    Asset/FileAssetProviderTest.cpp
    Asset/GameAssetFactoryTest.cpp
    Asset/GameAssetStorageTest.cpp
    Audio/AudioSamples.cpp
    Audio/MiniaudioAudioTest.cpp
    Audio/MiniaudioTest.cpp
    Collision2D/CollisionSpace2DTest.cpp
    Collision2D/Shape2DTest.cpp
    Common/TemporaryDirectory.cpp
    FileSystem/FileStreamTest.cpp
    FileSystem/MPQTest.cpp
    Foundation/AnyTest.cpp
    Foundation/ColorTest.cpp
    Foundation/ConfigTest.cpp
    Foundation/DateTimeTest.cpp
    Foundation/Geom2DTest.cpp
    Foundation/MathTest.cpp
    Foundation/Matrix4Test.cpp
    Foundation/NumericsTest.cpp
    Foundation/PointTest.cpp
    Foundation/RectTest.cpp
    Foundation/SequenceDictionaryTest.cpp
    Foundation/StringTest.cpp
    Foundation/Vector2Test.cpp
    Foundation/Vector3Test.cpp
    Foundation/Vector4Test.cpp
    Gameplay/CommandTest.cpp
    Gameplay/SpatialObject2DTest.cpp
    Graphics/ImageReadTest.cpp
    IO/BinaryReaderWriterTest.cpp
    IO/DumpStreamTest.cpp
    IO/ForkStreamTest.cpp
    IO/MemoryStreamTest.cpp
    Lua/LuaBytecodeTest.cpp
    Lua/LuaLexerTest.cpp
    Lua/LuaTableTest.cpp
    Module/GameModuleFactoryTest.cpp
    Module/GameModuleTreeTest.cpp
    Time/AlarmClockTest.cpp
    Time/TimelineTest.cpp
    Typography/FreeTypeTest.cpp
    UI/UIRendererBaseTest.cpp
    UI/UITransform3DTest.cpp
)
target_link_libraries(BibimTests PRIVATE Bibim stormlib miniaudio freetype)
target_compile_options(BibimTests PRIVATE ${BIBIM_WARNING_OPTIONS})
target_include_directories(BibimTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${BIBIM_EXTLIBS}/doctest-2.5.3/doctest)

target_sources(BibimTests PRIVATE Framework/PreferencesTest.cpp)

# The web has no threads, debugger output or user locale to test, and StandardGame
# is not tested there yet.
if(NOT BIBIM_WEB)
    target_sources(BibimTests PRIVATE
        Asset/GameAssetStorageThreadTest.cpp
        Diagnostics/SystemLoggerTest.cpp
        Foundation/EnvironmentTest.cpp
        Framework/StandardGameTest.cpp
    )
endif()

if(BIBIM_WINDOWS)
    target_sources(BibimTests PRIVATE Framework/GameFrameworkWindowsTest.cpp)
    add_test(NAME BibimTests COMMAND BibimTests --test-case-exclude=GameFramework*,StandardGame*)
    # Direct3D 9 needs a desktop: run with ctest -LE display where there is none.
    add_test(NAME GameTests COMMAND BibimTests --test-case=GameFramework*,StandardGame*)
    set_tests_properties(GameTests PROPERTIES LABELS display ENVIRONMENT BIBIM_AUDIO_DRIVER=null)
    # Built, not run: it checks that a BBMain game links.
    add_executable(BBMainLink WIN32 BBMainLink.cpp)
    target_link_libraries(BBMainLink PRIVATE Bibim)
    target_compile_options(BBMainLink PRIVATE ${BIBIM_WARNING_OPTIONS})
    return()
endif()

if(BIBIM_WEB)
    target_compile_options(BibimTests PRIVATE -fexceptions)
    target_link_options(BibimTests PRIVATE -fexceptions -sALLOW_MEMORY_GROWTH)
    # Playing audio needs a device thread, which a build without pthreads cannot start.
    add_test(NAME BibimTests COMMAND BibimTests
        "--test-case-exclude=miniaudio AudioDevice*,miniaudio BGM*,miniaudio SoundFX*,miniaudio engine*")
    return()
endif()

# Linux and macOS only: the SDL3 platform layer.
target_sources(BibimTests PRIVATE
    Framework/GameFrameworkTest.cpp
    Input/IMETest.cpp
    Input/MouseTest.cpp
    Platform/GameWindowTest.cpp
    Platform/OffscreenVideo.cpp
    Platform/PinLoadedLibraries.cpp
    Platform/SDL3Test.cpp
    UI/UIDrawingContextTest.cpp
)
target_link_libraries(BibimTests PRIVATE SDL3::SDL3)

set(BIBIM_GL_TEST_ENVIRONMENT "")
if(BIBIM_MACOS)
    find_library(BIBIM_EGL_LIBRARY NAMES EGL libEGL_angle)
    if(NOT BIBIM_EGL_LIBRARY)
        message(FATAL_ERROR "ANGLE's libEGL not found next to its libGLESv2.")
    endif()
    # SDL dlopens only libEGL.dylib and libGLESv2.dylib; point it at ANGLE's.
    string(APPEND BIBIM_GL_TEST_ENVIRONMENT
        "SDL_EGL_LIBRARY=${BIBIM_EGL_LIBRARY};SDL_OPENGL_LIBRARY=${BIBIM_GLES2_LIBRARY};")
    # Fullscreen in its own Space switches asynchronously; the tests use the
    # synchronous kind until the engine picks one for macOS (#195).
    string(APPEND BIBIM_GL_TEST_ENVIRONMENT "SDL_VIDEO_MAC_FULLSCREEN_SPACES=0;")
endif()

add_test(NAME BibimTests COMMAND BibimTests --test-case-exclude=Environment*,GameFramework*,Preferences*,StandardGame*)
# Audio plays on miniaudio's null backend instead of a real device.
set_tests_properties(BibimTests PROPERTIES ENVIRONMENT "${BIBIM_GL_TEST_ENVIRONMENT}BIBIM_AUDIO_DRIVER=null")

# Environment reads the process environment once, so each setting runs in its
# own process. The data directories are created under the build directory.
set(BIBIM_TEST_DATA ${CMAKE_CURRENT_BINARY_DIR}/environment)
# macOS ignores XDG_DATA_HOME and keeps app data under HOME, so entries that
# write app data also point HOME at the build directory.
if(BIBIM_MACOS)
    set(BIBIM_HOME_DATA "Library/Application Support")
    set(BIBIM_XDG_DATA "${BIBIM_TEST_DATA}/home/${BIBIM_HOME_DATA}")
else()
    set(BIBIM_HOME_DATA ".local/share")
    set(BIBIM_XDG_DATA "${BIBIM_TEST_DATA}/xdg")
endif()
add_test(NAME EnvironmentKorean COMMAND BibimTests --test-case=Environment*)
set_tests_properties(EnvironmentKorean PROPERTIES ENVIRONMENT
    "LC_ALL=;LC_MESSAGES=;LANG=ko_KR.UTF-8;XDG_DATA_HOME=${BIBIM_TEST_DATA}/xdg;HOME=${BIBIM_TEST_DATA}/home;BIBIM_EXPECTED_LOCALE=ko-KR;BIBIM_EXPECTED_APPDATA=${BIBIM_XDG_DATA}")
add_test(NAME EnvironmentJapaneseOverride COMMAND BibimTests --test-case=Environment*)
set_tests_properties(EnvironmentJapaneseOverride PROPERTIES ENVIRONMENT
    "LC_ALL=ja_JP.UTF-8;LC_MESSAGES=;LANG=ko_KR.UTF-8;XDG_DATA_HOME=relative;HOME=${BIBIM_TEST_DATA}/home;BIBIM_EXPECTED_LOCALE=ja-JP;BIBIM_EXPECTED_APPDATA=${BIBIM_TEST_DATA}/home/${BIBIM_HOME_DATA}")
add_test(NAME EnvironmentDefault COMMAND BibimTests --test-case=Environment*)
set_tests_properties(EnvironmentDefault PROPERTIES ENVIRONMENT
    "LC_ALL=;LC_MESSAGES=;LANG=C.UTF-8;XDG_DATA_HOME=;HOME=${BIBIM_TEST_DATA}/home;BIBIM_EXPECTED_LOCALE=en-US;BIBIM_EXPECTED_APPDATA=${BIBIM_TEST_DATA}/home/${BIBIM_HOME_DATA}")
add_test(NAME PreferencesTests COMMAND BibimTests --test-case=Preferences*)
set_tests_properties(PreferencesTests PROPERTIES ENVIRONMENT
    "XDG_DATA_HOME=${BIBIM_TEST_DATA}/preferences;HOME=${BIBIM_TEST_DATA}/preferences")
add_test(NAME GameFrameworkTests COMMAND BibimTests --test-case=GameFramework*)
set_tests_properties(GameFrameworkTests PROPERTIES ENVIRONMENT "${BIBIM_GL_TEST_ENVIRONMENT}")
add_test(NAME StandardGameTests COMMAND BibimTests --test-case=StandardGame*)
set_tests_properties(StandardGameTests PROPERTIES ENVIRONMENT
    "${BIBIM_GL_TEST_ENVIRONMENT}XDG_DATA_HOME=${BIBIM_TEST_DATA}/standardgame;HOME=${BIBIM_TEST_DATA}/standardgame;BIBIM_AUDIO_DRIVER=null")

add_executable(BBMainSmoke BBMainSmoke.cpp Platform/PinLoadedLibraries.cpp)
target_link_libraries(BBMainSmoke PRIVATE Bibim)
target_compile_options(BBMainSmoke PRIVATE ${BIBIM_WARNING_OPTIONS})
target_include_directories(BBMainSmoke PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME BBMainSmoke COMMAND BBMainSmoke --flag "two words")
set_tests_properties(BBMainSmoke PROPERTIES ENVIRONMENT
    "${BIBIM_GL_TEST_ENVIRONMENT}SDL_VIDEO_DRIVER=$<IF:$<BOOL:${BIBIM_MACOS}>,cocoa,offscreen>;BIBIM_EXPECTED_STARTUP_ARGS=$<TARGET_FILE:BBMainSmoke> --flag two words")
