#ifndef OSU_H
#define OSU_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "audio.h"
#include "beatmap.h"
#include "input.h"
#include "text.h"

#define OSU_SCREEN_WIDTH 1280
#define OSU_SCREEN_HEIGHT 720
#define OSU_PLAYER_SIZE 40
#define OSU_PLAYER_SPEED 200.0f

typedef enum {
    OSU_STATE_MENU = 0,
    OSU_STATE_PLAY = 1,
} OsuState;

typedef enum {
    JUDGE_PERFECT = 0,
    JUDGE_GOOD,
    JUDGE_MISS,
} OsuJudge;

typedef struct {
    int score;
    int maxCombo;
    int combo;
    int counts[3]; /* perfect, good, miss */
    double accuracy;
} OsuScore;

typedef struct {
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_Event event;
    int running;
    int playerX;
    int playerY;
    Uint32 lastTime;
    OsuState state;

    OsuAudio audio;
    OsuInput input;
    OsuBeatmap beatmap;
    OsuScore score;
    OsuText text;
    int hasBeatmap;
    double songTime;
    int hitJudgeCount;
    double judgementTimer;
} OsuGame;

void osu_init(OsuGame* game);
void osu_cleanup(OsuGame* game);
int osu_update(OsuGame* game, float deltaTime);
void osu_render(OsuGame* game);
int osu_load_beatmap(OsuGame* game, const char* path);

#endif
