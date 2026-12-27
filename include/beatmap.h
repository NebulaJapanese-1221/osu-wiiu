#ifndef BEATMAP_H
#define BEATMAP_H

#include <stdint.h>

#define OSU_MAX_SECTION 256
#define OSU_MAX_LINE 1024
#define OSU_MAX_CONTROL_POINTS 64

/* osu! judgement categories */
typedef enum {
    JUDGE_300 = 0,
    JUDGE_100,
    JUDGE_50,
    JUDGE_MISS,
} OsuJudge;

typedef struct {
    int x;
    int y;
} OsuPoint;

typedef struct {
    OsuPoint points[OSU_MAX_CONTROL_POINTS];
    int pointCount;
    double duration;   /* total slider travel time */
    double travelTime; /* time to traverse full control-point path */
} OsuSlider;

typedef struct {
    double time;
    double timingOffset;  /* per-object offset from .osu */
    double duration;      /* slider travel time or 0 for circles */
    int x;
    int y;
    int type;             /* 0=circle, 1=slider, 2=spinner */
    int hitsounds;
    int combination;
    int sliderEndX;
    int sliderEndY;
    OsuSlider slider;
} OsuHitObject;

typedef struct {
    char title[256];
    char artist[256];
    char creator[256];
    char musicPath[512];
    double bpm;
    double globalTimingOffset;
    int approachRate;
    int circleSize;
    int hitSound;
    int objectCount;
    int hitCircleCount;
    int sliderCount;
    int spinnerCount;
    OsuHitObject objects[512];
} OsuBeatmap;

typedef struct {
    int counts[4]; /* 300, 100, 50, miss */
    int maxCombo;
    int combo;
    double score;
    double accuracy;
} OsuScore;

int osu_beatmap_parse(const char* path, OsuBeatmap* beatmap);
void osu_beatmap_free(OsuBeatmap* beatmap);
int osu_beatmap_find_objects_before(const OsuBeatmap* beatmap, double time, int* out_count, int max);
double osu_beatmap_effective_time(const OsuBeatmap* beatmap, const OsuHitObject* obj);
double osu_beatmap_hit_window(const OsuBeatmap* beatmap, int judge); /* seconds */
double osu_beatmap_slider_progress(const OsuBeatmap* beatmap, const OsuHitObject* obj, double time); /* 0..1 */
int osu_beatmap_slider_hit(const OsuBeatmap* beatmap, const OsuHitObject* obj, double time); /* 1 if end hit within window */

#endif
