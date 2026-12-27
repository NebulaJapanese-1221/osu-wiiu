#ifndef AUDIO_H
#define AUDIO_H

#include <SDL2/SDL_mixer.h>

typedef struct {
    int initialized;
    Mix_Music* music;
} OsuAudio;

int osu_audio_init(OsuAudio* audio);
void osu_audio_shutdown(OsuAudio* audio);
int osu_audio_play_music(OsuAudio* audio, const char* path, int loops);
void osu_audio_stop_music(OsuAudio* audio);
Mix_Chunk* osu_audio_load_effect(const char* path);
void osu_audio_play_effect(Mix_Chunk* effect);

#endif
