#pragma once
#ifndef __BIBIM_CONFIG_H__
#define __BIBIM_CONFIG_H__

#if (defined(WINDOWS) || defined(WIN32) || defined(WIN64))
#    define BIBIM_PLATFORM_WINDOWS
#    define BIBIM_USE_DIRECTX9
#elif (defined(__EMSCRIPTEN__))
#    define BIBIM_PLATFORM_UNIX
#    define BIBIM_PLATFORM_WEB
#    define BIBIM_USE_OPENGLES2
#    define BIBIM_USE_SDL3
#    define BIBIM_USE_MINIAUDIO
#    define BIBIM_USE_MPQ
#elif (defined(ANDROID))
#    define BIBIM_PLATFORM_UNIX
#    define BIBIM_PLATFORM_ANDROID
#    define BIBIM_PLATFORM_MOBILE
#    define BIBIM_USE_OPENGLES2
#elif (defined(__APPLE__))
#    include <TargetConditionals.h>
#    define BIBIM_PLATFORM_UNIX
#    define BIBIM_PLATFORM_APPLE
#    define BIBIM_USE_OPENGLES2
#    if (defined(TARGET_OS_OSX) && TARGET_OS_OSX)
#        define BIBIM_PLATFORM_MACOS
#        define BIBIM_USE_SDL3
#    else
#        define BIBIM_PLATFORM_IOS
#        define BIBIM_PLATFORM_MOBILE
#    endif
#elif (defined(__linux__))
#    define BIBIM_PLATFORM_UNIX
#    define BIBIM_PLATFORM_LINUX
#    define BIBIM_USE_OPENGLES2
#    define BIBIM_USE_SDL3
#else
#    error "UNKNOWN PLATFORM"
#    define BIBIM_PLATFORM_UNKNOWN
#endif

#if (defined(BIBIM_PLATFORM_WINDOWS) || defined(BIBIM_PLATFORM_LINUX) || defined(BIBIM_PLATFORM_MACOS))
#    define BIBIM_PLATFORM_PC
#    define BIBIM_USE_MINIAUDIO
#    define BIBIM_USE_MPQ
#endif

#if (defined(BIBIM_PLATFORM_LINUX) || defined(BIBIM_PLATFORM_MACOS) || defined(BIBIM_PLATFORM_WEB))
#    define BIBIM_PLATFORM_POSIX
#endif

#if (defined(DEBUG) || defined(_DEBUG))
#    define BIBIM_DEBUG
#    define BIBIM_USE_DIAGNOSTICS
#else
#    define BIBIM_RELEASE
#    define BIBIM_USE_DIAGNOSTICS
#endif

#if (defined(_MSC_VER))
#    define BIBIM_COMPILER_MSVC
#    define NOMINMAX
#else
#    define BIBIM_COMPILER_GCC
#endif

#if (defined(__LP64__) || defined(_WIN64))
#    define BIBIM_64BIT
#else
#    define BIBIM_32BIT
#endif

#if (__cplusplus >= 201103L || (defined(_MSC_VER) && _MSC_VER >= 1600))
#    define BIBIM_CPLUSPLUS_0X
#endif

#endif
