#include "audio.h"
#include <stdio.h>

int osu_audio_init(OsuAudio* audio) {
    audio->initialized = 0;
    audio->music = NULL;

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) < 0) {
        fprintf(stderr, "Mix_OpenAudio error: %s\n", Mix_GetError());
        return -1;
    }

    audio->initialized = 1;
    return 0;
}

void osu_audio_shutdown(OsuAudio* audio) {
    if (audio->music) {
        Mix_FreeMusic(audio->music);
        audio->music = NULL;
    }
    if (audio->initialized) {
        Mix_CloseAudio();
        audio->initialized = 0;
    }
}

int osu_audio_play_music(OsuAudio* audio, const char* path, int loops) {
    if (!audio->initialized)
        return -1;

    if (audio->music)
        Mix_FreeMusic(audio->music);

    audio->music = Mix_LoadMUS(path);
    if (!audio->music) {
        fprintf(stderr, "Mix_LoadMUS error: %s\n", Mix_GetError());
        return -1;
    }

    if (Mix_PlayMusic(audio->music, loops) < 0) {
        fprintf(stderr, "Mix_PlayMusic error: %s\n", Mix_GetError());
        return -1;
    }

    return 0;
}

void osu_audio_stop_music(OsuAudio* audio) {
    if (audio->initialized)
        Mix_HaltMusic();
}

Mix_Chunk* osu_audio_load_effect(const char* path) {
    return Mix_LoadWAV(path);
}

void osu_audio_play_effect(Mix_Chunk* effect) {
    if (effect)
        Mix_PlayChannel(-1, effect, 0);
}
