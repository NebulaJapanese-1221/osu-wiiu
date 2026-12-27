#include "input.h"
#include <stdio.h>

static SDL_GameController* gamepad = NULL;

void osu_input_init(void) {
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "SDL_GameControllerInit error: %s\n", SDL_GetError());
        return;
    }
}

void osu_input_poll(OsuInput* input) {
    input->left = input->right = input->up = input->down = 0;
    input->a = input->b = input->x = input->y = 0;
    input->start = input->back = 0;
    input->lthumb = input->rthumb = 0;
    input->ltrigger = input->rtrigger = 0;
    input->lx = input->ly = input->rx = input->ry = 0.0f;
    input->gamepadConnected = 0;

    if (gamepad == NULL) {
        gamepad = SDL_GameControllerOpen(0);
    }
    if (gamepad == NULL) {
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
        return;
    }

    input->gamepadConnected = 1;

    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) input->left = 1;
    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) input->right = 1;
    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_DPAD_UP)) input->up = 1;
    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) input->down = 1;

    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_A)) input->a = 1;
    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_B)) input->b = 1;
    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_X)) input->x = 1;
    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_Y)) input->y = 1;

    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_START)) input->start = 1;
    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_BACK)) input->back = 1;
    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_LEFTSTICK)) input->lthumb = 1;
    if (SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_RIGHTSTICK)) input->rthumb = 1;

    input->ltrigger = SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) ? 1 : 0;
    input->rtrigger = SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) ? 1 : 0;

    Sint16 axisX = SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_LEFTX);
    Sint16 axisY = SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_LEFTY);
    Sint16 axisRX = SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_RIGHTX);
    Sint16 axisRY = SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_RIGHTY);

    input->lx = axisX / 32767.0f;
    input->ly = axisY / 32767.0f;
    input->rx = axisRX / 32767.0f;
    input->ry = axisRY / 32767.0f;
}
