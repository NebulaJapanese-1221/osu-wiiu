#include "osu.h"
#include "render.h"
#include "download.h"
#include <whb/log.h>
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

    const char* fontCandidates[] = {
        "/mnt/sdcard/fonts/Digital-7.ttf",
        "/mnt/sdcard/assets/fonts/Digital-7.ttf",
        "assets/fonts/Digital-7.ttf",
        "fonts/Digital-7.ttf",
    };
    int fontLoaded = 0;
    for (int i = 0; i < 4 && !fontLoaded; i++) {
        if (osu_text_init(&game->text, fontCandidates[i], 24) == 0)
            fontLoaded = 1;
        else
            memset(&game->text, 0, sizeof(game->text));
    }
    if (!fontLoaded)
        fprintf(stderr, "Font not found, text disabled\n");
}

void osu_cleanup(OsuGame* game) {
    osu_audio_shutdown(&game->audio);
    osu_text_shutdown(&game->text);
    IMG_Quit();
    SDL_DestroyRenderer(game->renderer);
    SDL_DestroyWindow(game->window);
    SDL_Quit();
}

/* Download a beatmapset by id to a local path, then load its .osu if available.
   Returns 0 on success. (Extraction of .osz archives is not performed here.) */
int osu_download_beatmap(OsuGame* game, uint32_t beatmapset_id, const char* destPath) {
    if (osu_download_beatmap_set(beatmapset_id, destPath) != 0)
        return -1;

    char osuPath[600];
    snprintf(osuPath, sizeof(osuPath), "%s", destPath);
    /* If the download is a directory-style or already an .osu, try to load it.
       For .osz archives, extraction is left as a follow-up step. */
    if (osu_beatmap_parse(osuPath, &game->beatmap) == 0) {
        game->hasBeatmap = 1;
        game->state = OSU_STATE_PLAY;
        game->songTime = 0;
        game->hitJudgeCount = 0;
        memset(&game->score, 0, sizeof(game->score));
        return 0;
    }
    return -1;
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

/* Apply a judgement to the running score with combo and scoring formula. */
static void osu_apply_judge(OsuGame* game, int judge) {
    int points = 0;
    switch (judge) {
        case JUDGE_300: points = 300; game->score.counts[0]++; break;
        case JUDGE_100: points = 100; game->score.counts[1]++; break;
        case JUDGE_50:  points = 50;  game->score.counts[2]++; break;
        default:        points = 0;   game->score.counts[3]++; game->score.combo = 0; break;
    }
    if (judge != JUDGE_MISS) {
        game->score.combo++;
        if (game->score.combo > game->score.maxCombo) game->score.maxCombo = game->score.combo;
    }
    /* score = points * (300/combo-scaled) + combo bonus, capped per object */
    double bonus = game->score.combo > 1 ? game->score.combo * 0.5 * (judge == JUDGE_MISS ? 0 : 1) : 0;
    game->score.score += points + bonus;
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
            /* demo: press 'down' to download beatmapset 320118 to SD card */
            if (game->input.down && !game->hasBeatmap) {
                if (osu_download_beatmap(game, 320118, "/mnt/sdcard/osu/320118.osz") == 0)
                    WHBLogPrintf("Downloaded beatmap 320118\n");
                else
                    WHBLogPrintf("Download failed\n");
            }
            break;
        }
        case OSU_STATE_PLAY: {
            if (game->input.back) {
                game->state = OSU_STATE_MENU;
                break;
            }

            /* Judge hit objects using osu! standard windows (300/100/50/180ms). */
            for (int i = game->hitJudgeCount; i < game->beatmap.objectCount; i++) {
                OsuHitObject* obj = &game->beatmap.objects[i];
                double eff = osu_beatmap_effective_time(&game->beatmap, obj);
                double dt = game->songTime - eff;

                /* skip until the earliest window opens */
                double earliest = osu_beatmap_hit_window(&game->beatmap, JUDGE_50) * -1.0;
                if (obj->type == 1) {
                    double end = eff + obj->slider.travelTime;
                    earliest = (end - osu_beatmap_hit_window(&game->beatmap, JUDGE_50)) - eff;
                }
                if (dt < earliest)
                    break; /* not yet reachable */

                int hitPressed = game->input.a || game->input.b || game->input.x || game->input.y;

                if (obj->type == 1) {
                    /* slider: judge the end hit; progress shown for rendering */
                    if (osu_beatmap_slider_hit(&game->beatmap, obj, game->songTime) && hitPressed) {
                        double edt = game->songTime - (eff + obj->slider.travelTime);
                        int judge = JUDGE_MISS;
                        if (fabs(edt) <= osu_beatmap_hit_window(&game->beatmap, JUDGE_300)) judge = JUDGE_300;
                        else if (fabs(edt) <= osu_beatmap_hit_window(&game->beatmap, JUDGE_100)) judge = JUDGE_100;
                        else if (fabs(edt) <= osu_beatmap_hit_window(&game->beatmap, JUDGE_50)) judge = JUDGE_50;
                        osu_apply_judge(game, judge);
                        game->hitJudgeCount = i + 1;
                    } else if (game->songTime > eff + obj->slider.travelTime + osu_beatmap_hit_window(&game->beatmap, JUDGE_MISS)) {
                        osu_apply_judge(game, JUDGE_MISS);
                        game->hitJudgeCount = i + 1;
                    }
                    continue;
                }

                int dx = game->playerX - obj->x;
                int dy = game->playerY - obj->y;
                int dist2 = dx * dx + dy * dy;
                int radius = game->beatmap.circleSize * 2;
                int radius2 = radius * radius;
                int near = dist2 < radius2;

                if (near && hitPressed && dt >= -osu_beatmap_hit_window(&game->beatmap, JUDGE_50)
                    && dt <= osu_beatmap_hit_window(&game->beatmap, JUDGE_50)) {
                    int judge;
                    if (fabs(dt * 1000.0) <= osu_beatmap_hit_window(&game->beatmap, JUDGE_300) * 1000.0) judge = JUDGE_300;
                    else if (fabs(dt * 1000.0) <= osu_beatmap_hit_window(&game->beatmap, JUDGE_100) * 1000.0) judge = JUDGE_100;
                    else judge = JUDGE_50;
                    osu_apply_judge(game, judge);
                    game->hitJudgeCount = i + 1;
                } else if (dt > osu_beatmap_hit_window(&game->beatmap, JUDGE_MISS)) {
                    osu_apply_judge(game, JUDGE_MISS);
                    game->hitJudgeCount = i + 1;
                }
            }

            /* recompute accuracy */
            int total = game->score.counts[0] + game->score.counts[1] + game->score.counts[2] + game->score.counts[3];
            if (total > 0)
                game->score.accuracy = (double)(
                    game->score.counts[0] * 1.0 +
                    game->score.counts[1] * 0.6 +
                    game->score.counts[2] * 0.3) / total;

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

        /* Draw sliders as lines with a head circle */
        int visibleAll = 0;
        osu_beatmap_find_objects_before(&game->beatmap, game->songTime, &visibleAll, 64);
        for (int i = 0; i < visibleAll; i++) {
            OsuHitObject* obj = &game->beatmap.objects[i];
            if (obj->type == 1) {
                double prog = osu_beatmap_slider_progress(&game->beatmap, obj, game->songTime);
                int hx = obj->x - 20;
                int hy = obj->y - 20;
                int ex = obj->sliderEndX - 20;
                int ey = obj->sliderEndY - 20;
                /* draw path as a thick line (approximated by filled rects/lines) */
                SDL_SetRenderDrawColor(game->renderer, 255, 200, 0, 255);
                int steps = 16;
                int prevX = hx, prevY = hy;
                for (int s = 1; s <= steps; s++) {
                    double t = (double)s / steps;
                    int cx = (int)(hx + (ex - hx) * t);
                    int cy = (int)(hy + (ey - hy) * t);
                    SDL_Rect seg = { prevX, prevY, cx - prevX + 4, cy - prevY + 4 };
                    SDL_RenderFillRect(game->renderer, &seg);
                    prevX = cx; prevY = cy;
                }
                /* head */
                SDL_SetRenderDrawColor(game->renderer, 0, 200, 255, 255);
                SDL_Rect head = { hx, hy, 40, 40 };
                SDL_RenderFillRect(game->renderer, &head);
                (void)prog;
            }
        }

        /* Draw hit objects as circles */
        for (int i = 0; i < visibleAll; i++) {
            OsuHitObject* obj = &game->beatmap.objects[i];
            if (obj->type == 1) continue; /* sliders drawn above */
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
                 (int)game->score.score, game->score.combo, game->score.accuracy * 100.0);
        osu_text_draw(&game->text, game->renderer, scoreBuf, 20, 20, 255, 255, 255);

        char comboBuf[64];
        snprintf(comboBuf, sizeof(comboBuf), "x%d", game->score.combo);
        osu_text_draw(&game->text, game->renderer, comboBuf, OSU_SCREEN_WIDTH - 200, 20, 255, 200, 0);
    }

    SDL_RenderPresent(game->renderer);
}
