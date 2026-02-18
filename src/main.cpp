#include "game.hpp"
#include <cstdio>

// ---------------------------------------------------------------------------
// main.cpp — Entry point
//
// Controls:
//   Arrow keys       — move your avatar
//   WASD             — pan the camera
//   1 / 2 / 3        — switch environment (Library / Classroom / Round Table)
//   Escape           — quit
//   Any key / mouse  — triggers activity (avatar becomes ACTIVE / FOCUSED)
// ---------------------------------------------------------------------------

int main(int /*argc*/, char* /*argv*/[]) {
    Game game;

    if (!game.init()) {
        std::fprintf(stderr, "Failed to initialise StudyWorld. "
                     "Is SDL2 installed?\n");
        return 1;
    }

    game.run();
    return 0;
}
