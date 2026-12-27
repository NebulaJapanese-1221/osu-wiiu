#include "text.h"
#include <stdio.h>
#include <SDL2/SDL_ttf.h>

int osu_text_init(OsuText* text, const char* fontPath, int ptSize) {
    text->font = NULL;
    text->initialized = 0;

    if (TTF_Init() != 0) {
        fprintf(stderr, "TTF_Init error: %s\n", TTF_GetError());
        return -1;
    }

    text->font = TTF_OpenFont(fontPath, ptSize);
    if (!text->font) {
        fprintf(stderr, "TTF_OpenFont error: %s\n", TTF_GetError());
        return -1;
    }

    text->initialized = 1;
    return 0;
}

void osu_text_shutdown(OsuText* text) {
    if (text->font) {
        TTF_CloseFont(text->font);
        text->font = NULL;
    }
    text->initialized = 0;
}

void osu_text_draw(OsuText* text, SDL_Renderer* renderer, const char* str, int x, int y, int r, int g, int b) {
    if (!text->font || !str) return;

    SDL_Color color = { r, g, b, 255 };
    SDL_Surface* surf = TTF_RenderText_Blended(text->font, str, color);
    if (!surf) return;

    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (tex) {
        SDL_Rect dst = { x, y, surf->w, surf->h };
        SDL_RenderCopy(renderer, tex, NULL, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

int osu_text_width(OsuText* text, const char* str) {
    if (!text->font || !str) return 0;
    int w = 0, h = 0;
    TTF_SizeText(text->font, str, &w, &h);
    return w;
}
