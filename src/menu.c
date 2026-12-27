#include "menu.h"
#include "osu.h"
#include <stdio.h>

int osu_menu_update(OsuGame* game, float deltaTime) {
    (void)deltaTime;
    if (game->input.start && game->hasBeatmap)
        game->state = OSU_STATE_PLAY;
    return game->running;
}

void osu_menu_render(OsuGame* game) {
    (void)game;
}
