#pragma once
#ifndef __BIBIM_GAMEFRAMEWORK_SDL3_H__
#define __BIBIM_GAMEFRAMEWORK_SDL3_H__

#include <Bibim/FWD.h>
#if (defined(BIBIM_USE_SDL3))

#include <Bibim/GameFrameworkBase.h>

union SDL_Event;

namespace Bibim
{
    class GameFramework : public GameFrameworkBase
    {
        BBThisIsNoncopyableClass(GameFramework);
        public:
            virtual ~GameFramework();

            virtual void Exit();

            // BBMain passes main's arguments here before the game is created.
            static void SetCommandLine(int argc, const char* const* argv);

            // BBMain runs the game that create makes on SDL's main callbacks.
            static int Main(int argc, char** argv, GameFramework* (*create)());

        protected:
            GameFramework();
            GameFramework(int width, int height);

            void Construct(int width, int height);

        private:
            bool Begin();
            bool HandleEvent(const SDL_Event& event);

            friend struct GameFrameworkCallbacks;

            bool videoInitialized;
    };
}

#endif
#endif
