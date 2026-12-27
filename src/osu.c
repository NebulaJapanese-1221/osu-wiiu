#include "osu.h"
#include "render.h"
#include <stdio.h>
#include <string.h>

void osu_init(OsuGame* game) {
    memset(game, 0, sizeof(*game));
    game->running = 1;
    game->playerX = OSU_SCREEN_WIDTH / 2;
    game->playerY = OSU_SCREEN_HEIGHT / 2;
    game->lastTime = SDL_GetTicks();
    game->state = OSU_STATE_MENU;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        fprintf(stderr, "SDL_Init error: %s\n", SDL_GetError());
        game->running = 0;
        return;
    }

    game->window = SDL_CreateWindow("osu! Wii U",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        OSU_SCREEN_WIDTH, OSU_SCREEN_HEIGHT,
        SDL_WINDOW_SHOWN);

    if (!game->window) {
        fprintf(stderr, "SDL_CreateWindow error: %s\n", SDL_GetError());
        SDL_Quit();
        game->running = 0;
        return;
    }

    game->renderer = SDL_CreateRenderer(game->window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    if (!game->renderer) {
        fprintf(stderr, "SDL_CreateRenderer error: %s\n", SDL_GetError());
        SDL_DestroyWindow(game->window);
        SDL_Quit();
        game->running = 0;
        return;
    }

    if (IMG_Init(IMG_INIT_PNG) == 0) {
        fprintf(stderr, "IMG_Init error: %s\n", IMG_GetError());
        game->running = 0;
        return;
    }

    if (osu_audio_init(&game->audio) < 0) {
        fprintf(stderr, "Audio init failed, continuing without audio\n");
    }

    osu_input_init();

    if (osu_text_init(&game->text, "/mnt/sdcard/fonts/Digital-7.ttf", 24) < 0) {
        /* fall back to a built-in placeholder: no font, but keep going */
        fprintf(stderr, "Font not found, text disabled\n");
        memset(&game->text, 0, sizeof(game->text));
    }
}

void osu_cleanup(OsuGame* game) {
    osu_audio_shutdown(&game->audio);
    osu_text_shutdown(&game->text);
    IMG_Quit();
    SDL_DestroyRenderer(game->renderer);
    SDL_DestroyWindow(game->window);
    SDL_Quit();
}

int osu_load_beatmap(OsuGame* game, const char* path) {
    if (osu_beatmap_parse(path, &game->beatmap) == 0) {
        game->hasBeatmap = 1;
        game->state = OSU_STATE_PLAY;
        game->songTime = 0;
        game->hitJudgeCount = 0;
        memset(&game->score, 0, sizeof(game->score));
        return 0;
    }
    return -1;
}

int osu_update(OsuGame* game, float deltaTime) {
    osu_input_poll(&game->input);

    while (SDL_PollEvent(&game->event)) {
        switch (game->event.type) {
            case SDL_QUIT:
                game->running = 0;
                break;
            default:
                break;
        }
    }

    game->songTime += deltaTime;

    switch (game->state) {
        case OSU_STATE_MENU: {
            if (game->input.start && game->hasBeatmap)
                game->state = OSU_STATE_PLAY;
            break;
        }
        case OSU_STATE_PLAY: {
            if (game->input.back) {
                game->state = OSU_STATE_MENU;
                break;
            }

            /* Judge hit objects within hit window that the player touched */
            int window = 60; /* ms tolerance -> ~0.06s */
            for (int i = game->hitJudgeCount; i < game->beatmap.objectCount; i++) {
                OsuHitObject* obj = &game->beatmap.objects[i];
                double eff = osu_beatmap_effective_time(&game->beatmap, obj);
                double dt = game->songTime - eff;

                if (dt < -window / 1000.0)
                    break; /* not yet reachable */

                int dx = game->playerX - obj->x;
                int dy = game->playerY - obj->y;
                int dist2 = dx * dx + dy * dy;
                int radius2 = (game->beatmap.circleSize * 2) * (game->beatmap.circleSize * 2);

                int hitPressed = game->input.a || game->input.b || game->input.x || game->input.y;
                int near = dist2 < radius2;

                if (near && hitPressed && dt > -window / 1000.0 && dt < window / 1000.0) {
                    if (dt > -20.0 / 1000.0 && dt < 20.0 / 1000.0) {
                        game->score.counts[0]++;
                        game->score.combo++;
                        if (game->score.combo > game->score.maxCombo) game->score.maxCombo = game->score.combo;
                        game->score.score += 300000 + game->score.combo * 10;
                    } else {
                        game->score.counts[1]++;
                        game->score.combo++;
                        if (game->score.combo > game->score.maxCombo) game->score.maxCombo = game->score.combo;
                        game->score.score += 100000;
                    }
                    game->hitJudgeCount = i + 1;
                } else if (dt > window / 1000.0) {
                    /* object passed without being hit -> miss */
                    game->score.counts[2]++;
                    game->score.combo = 0;
                    game->hitJudgeCount = i + 1;
                }
            }

            /* recompute accuracy */
            int total = game->score.counts[0] + game->score.counts[1] + game->score.counts[2];
            if (total > 0)
                game->score.accuracy = (double)(game->score.counts[0] * 1.0 + game->score.counts[1] * 0.6) / total;

            int dx = 0, dy = 0;
            if (game->input.gamepadConnected) {
                dx = (int)(game->input.lx * OSU_PLAYER_SPEED * deltaTime * 2.0f);
                dy = (int)(game->input.ly * OSU_PLAYER_SPEED * deltaTime * 2.0f);
                if (dx == 0 && dy == 0) {
                    if (game->input.left) dx = -(int)(OSU_PLAYER_SPEED * deltaTime);
                    if (game->input.right) dx = (int)(OSU_PLAYER_SPEED * deltaTime);
                    if (game->input.up) dy = -(int)(OSU_PLAYER_SPEED * deltaTime);
                    if (game->input.down) dy = (int)(OSU_PLAYER_SPEED * deltaTime);
                }
            } else {
                if (game->input.left) dx = -(int)(OSU_PLAYER_SPEED * deltaTime);
                if (game->input.right) dx = (int)(OSU_PLAYER_SPEED * deltaTime);
                if (game->input.up) dy = -(int)(OSU_PLAYER_SPEED * deltaTime);
                if (game->input.down) dy = (int)(OSU_PLAYER_SPEED * deltaTime);
            }
            game->playerX += dx;
            game->playerY += dy;
            break;
        }
    }

    return game->running;
}

void osu_render(OsuGame* game) {
    SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 255);
    SDL_RenderClear(game->renderer);

    if (game->state == OSU_STATE_MENU) {
        SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255);
        SDL_Rect title = { OSU_SCREEN_WIDTH / 2 - 200, OSU_SCREEN_HEIGHT / 2 - 40, 400, 80 };
        SDL_RenderFillRect(game->renderer, &title);
        SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 255);
        /* draw text via simple rect placeholder */
    } else {
        SDL_Rect playerRect = { game->playerX - OSU_PLAYER_SIZE / 2,
                                game->playerY - OSU_PLAYER_SIZE / 2,
                                OSU_PLAYER_SIZE, OSU_PLAYER_SIZE };
        SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(game->renderer, &playerRect);

        /* Draw hit objects as circles */
        int visible = 0;
        osu_beatmap_find_objects_before(&game->beatmap, game->songTime, &visible, 16);
        for (int i = 0; i < visible; i++) {
            OsuHitObject* obj = &game->beatmap.objects[i];
            int cx = obj->x - 20;
            int cy = obj->y - 20;
            if (cx < -40 || cy < -40 || cx > OSU_SCREEN_WIDTH || cy > OSU_SCREEN_HEIGHT)
                continue;
            SDL_SetRenderDrawColor(game->renderer, 0, 200, 255, 255);
            SDL_Rect circle = { cx, cy, 40, 40 };
            SDL_RenderFillRect(game->renderer, &circle);
        }

        char scoreBuf[128];
        snprintf(scoreBuf, sizeof(scoreBuf), "Score: %d   Combo: %d   Acc: %.2f%%",
                 game->score.score, game->score.combo, game->score.accuracy * 100.0);
        osu_text_draw(&game->text, game->renderer, scoreBuf, 20, 20, 255, 255, 255);

        char comboBuf[64];
        snprintf(comboBuf, sizeof(comboBuf), "x%d", game->score.combo);
        osu_text_draw(&game->text, game->renderer, comboBuf, OSU_SCREEN_WIDTH - 200, 20, 255, 200, 0);
    }

    SDL_RenderPresent(game->renderer);
}
