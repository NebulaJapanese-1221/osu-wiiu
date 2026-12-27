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
}

void osu_cleanup(OsuGame* game) {
    osu_audio_shutdown(&game->audio);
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
        char mpath[512];
        snprintf(mpath, sizeof(mpath), "%s", path);
        /* music path would be alongside beatmap; optional */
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
            if (game->input.start) {
                /* placeholder: no beatmap loaded yet */
            }
            if (game->input.back || game->input.a) {
                /* could start gameplay if a beatmap is loaded */
            }
            break;
        }
        case OSU_STATE_PLAY: {
            if (game->input.back) {
                game->state = OSU_STATE_MENU;
                break;
            }
            if (game->input.left)
                game->playerX -= (int)(OSU_PLAYER_SPEED * deltaTime);
            if (game->input.right)
                game->playerX += (int)(OSU_PLAYER_SPEED * deltaTime);
            if (game->input.up)
                game->playerY -= (int)(OSU_PLAYER_SPEED * deltaTime);
            if (game->input.down)
                game->playerY += (int)(OSU_PLAYER_SPEED * deltaTime);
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
    }

    SDL_RenderPresent(game->renderer);
}
