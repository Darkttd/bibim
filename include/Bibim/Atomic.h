#pragma once
#ifndef __BIBIM_ATOMIC_H__
#define __BIBIM_ATOMIC_H__

#include <Bibim/FWD.h>
#if defined(BIBIM_PLATFORM_WINDOWS)
#    ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#    endif
#    include <windows.h>
#endif

namespace Bibim
{
    class Atomic
    {
        BBThisIsStaticClass(Atomic);
        public:
            static inline void Increment(long& variable);
            static inline long Decrement(long& variable); // returns the new value
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////

    void Atomic::Increment(long& variable)
    {
#       if (defined(BIBIM_PLATFORM_WINDOWS))
            ::InterlockedIncrement(&variable);
#       elif (defined(BIBIM_COMPILER_GCC))
            __sync_fetch_and_add(&variable, 1);
#       else
            variable++;
#       endif
    }

    long Atomic::Decrement(long& variable)
    {
#       if (defined(BIBIM_PLATFORM_WINDOWS))
            return ::InterlockedDecrement(&variable);
#       elif (defined(BIBIM_COMPILER_GCC))
            return __sync_sub_and_fetch(&variable, 1);
#       else
            return --variable;
#       endif
    }
}

#endif
