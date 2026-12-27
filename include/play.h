#ifndef PLAY_H
#define PLAY_H

#include "osu.h"

int osu_play_start(OsuGame* game, const char* beatmapPath);
void osu_play_update(OsuGame* game, float deltaTime);
void osu_play_render(OsuGame* game);

#endif
