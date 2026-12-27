#ifndef INPUT_H
#define INPUT_H

#include <SDL2/SDL.h>

typedef struct {
    int left;
    int right;
    int up;
    int down;
    int a;
    int b;
    int x;
    int y;
    int start;
    int back;
} OsuInput;

void osu_input_poll(OsuInput* input);

#endif
