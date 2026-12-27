#ifndef RENDER_H
#define RENDER_H

#include <SDL2/SDL.h>

typedef struct {
    SDL_Texture* texture;
    int width;
    int height;
} OsuTexture;

int osu_texture_load(OsuTexture* tex, SDL_Renderer* renderer, const char* path);
void osu_texture_unload(OsuTexture* tex);
void osu_texture_draw(OsuTexture* tex, SDL_Renderer* renderer, int x, int y, int scale);

#endif
