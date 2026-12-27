#include <whb/proc.h>
#include <whb/log.h>

#include "osu.h"

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    WHBProcInit();

    OsuGame game;
    osu_init(&game);

    if (!game.running) {
        WHBLogPrintf("Failed to initialize game\n");
        return -1;
    }

    while (game.running) {
        Uint32 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - game.lastTime) / 1000.0f;
        game.lastTime = currentTime;

        if (!osu_update(&game, deltaTime))
            break;

        osu_render(&game);

        if (!WHBProcIsRunning())
            game.running = 0;
    }

    osu_cleanup(&game);
    WHBLogPrintf("Game exited\n");
    return 0;
}
