#ifndef BEATMAP_H
#define BEATMAP_H

#include <stdint.h>

#define OSU_MAX_SECTION 256
#define OSU_MAX_LINE 1024

typedef struct {
    double time;
    int x;
    int y;
    int type;       /* 0=hit circle, 1=slider, 2=spinner */
    int hitsounds;
    int combination;
    double duration;
} OsuHitObject;

typedef struct {
    char title[256];
    char artist[256];
    char creator[256];
    double bpm;
    int approachRate;
    int hitSound;
    int objectCount;
    int hitCircleCount;
    int sliderCount;
    int spinnerCount;
    OsuHitObject objects[512];
} OsuBeatmap;

int osu_beatmap_parse(const char* path, OsuBeatmap* beatmap);
void osu_beatmap_free(OsuBeatmap* beatmap);
int osu_beatmap_find_objects_before(const OsuBeatmap* beatmap, double time, int* out_count, int max);

#endif
