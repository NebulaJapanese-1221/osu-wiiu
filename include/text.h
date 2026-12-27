#ifndef TEXT_H
#define TEXT_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

typedef struct {
    TTF_Font* font;
    int initialized;
} OsuText;

int osu_text_init(OsuText* text, const char* fontPath, int ptSize);
void osu_text_shutdown(OsuText* text);
void osu_text_draw(OsuText* text, SDL_Renderer* renderer, const char* str, int x, int y, int r, int g, int b);
int osu_text_width(OsuText* text, const char* str);

#endif
