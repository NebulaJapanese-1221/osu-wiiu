#include "render.h"
#include <SDL2/SDL_image.h>
#include <stdio.h>

int osu_texture_load(OsuTexture* tex, SDL_Renderer* renderer, const char* path) {
    tex->texture = NULL;

    SDL_Surface* surf = IMG_Load(path);
    if (!surf) {
        fprintf(stderr, "IMG_Load error: %s\n", IMG_GetError());
        return -1;
    }

    tex->texture = SDL_CreateTextureFromSurface(renderer, surf);
    tex->width = surf->w;
    tex->height = surf->h;

    SDL_FreeSurface(surf);

    if (!tex->texture) {
        fprintf(stderr, "SDL_CreateTextureFromSurface error: %s\n", SDL_GetError());
        return -1;
    }

    return 0;
}

void osu_texture_unload(OsuTexture* tex) {
    if (tex->texture) {
        SDL_DestroyTexture(tex->texture);
        tex->texture = NULL;
    }
}

void osu_texture_draw(OsuTexture* tex, SDL_Renderer* renderer, int x, int y, int scale) {
    if (!tex->texture) return;
    SDL_Rect dst = { x, y, tex->width * scale, tex->height * scale };
    SDL_RenderCopy(renderer, tex->texture, NULL, &dst);
}
