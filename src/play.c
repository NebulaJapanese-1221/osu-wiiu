#include "play.h"
#include "osu.h"
#include <stdio.h>

int osu_play_start(OsuGame* game, const char* beatmapPath) {
    if (osu_load_beatmap(game, beatmapPath) == 0)
        return 0;
    return -1;
}

void osu_play_update(OsuGame* game, float deltaTime) {
    (void)deltaTime;
}

void osu_play_render(OsuGame* game) {
    (void)game;
}
