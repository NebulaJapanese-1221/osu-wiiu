#include "input.h"

void osu_input_poll(OsuInput* input) {
    input->left = input->right = input->up = input->down = 0;
    input->a = input->b = input->x = input->y = 0;
    input->start = input->back = 0;

    const Uint8* keys = SDL_GetKeyboardState(NULL);
    if (keys[SDL_SCANCODE_LEFT]) input->left = 1;
    if (keys[SDL_SCANCODE_RIGHT]) input->right = 1;
    if (keys[SDL_SCANCODE_UP]) input->up = 1;
    if (keys[SDL_SCANCODE_DOWN]) input->down = 1;
    if (keys[SDL_SCANCODE_Z]) input->a = 1;
    if (keys[SDL_SCANCODE_X]) input->b = 1;
    if (keys[SDL_SCANCODE_A]) input->x = 1;
    if (keys[SDL_SCANCODE_S]) input->y = 1;
    if (keys[SDL_SCANCODE_RETURN]) input->start = 1;
    if (keys[SDL_SCANCODE_ESCAPE]) input->back = 1;
}
