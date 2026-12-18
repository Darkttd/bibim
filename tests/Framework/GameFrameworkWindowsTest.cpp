// Opens a real Direct3D 9 window; runs in the GameTests CTest entry.
#include <Bibim/Config.h>
#include <Bibim/GameFramework.h>
#include <doctest.h>

using namespace Bibim;

namespace
{
    class CountingGame : public GameFramework
    {
        public:
            CountingGame()
                : frames(0)
            {
                SetFixedTimeStep(false);
            }

            int frames;

        protected:
            virtual void Draw()
            {
                if (++frames == 3)
                    Exit();
            }
    };
}

TEST_CASE("GameFramework::Run draws frames until the game exits")
{
    CountingGame game;
    game.Run();
    CHECK(game.frames == 3);
}
