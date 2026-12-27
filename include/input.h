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
    int lthumb;
    int rthumb;
    int ltrigger;
    int rtrigger;
    float lx;
    float ly;
    float rx;
    float ry;
    int gamepadConnected;
} OsuInput;

void osu_input_init(void);
void osu_input_poll(OsuInput* input);

#endif
