#include "beatmap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static char* trim(char* s) {
    while (*s && isspace((unsigned char)*s)) s++;
    char* end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) end--;
    *end = '\0';
    return s;
}

static int parse_int(const char* s, int* out) {
    char* end;
    long v = strtol(s, &end, 10);
    if (end == s) return -1;
    *out = (int)v;
    return 0;
}

static int parse_double(const char* s, double* out) {
    char* end;
    double v = strtod(s, &end);
    if (end == s) return -1;
    *out = v;
    return 0;
}

int osu_beatmap_parse(const char* path, OsuBeatmap* beatmap) {
    FILE* f = fopen(path, "r");
    if (!f) return -1;

    memset(beatmap, 0, sizeof(*beatmap));
    beatmap->objectCount = beatmap->hitCircleCount = beatmap->sliderCount = beatmap->spinnerCount = 0;
    beatmap->globalTimingOffset = 0;

    char line[OSU_MAX_LINE];
    int in_objects = 0;
    int in_timing = 0;

    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = '\0';

        if (strcmp(line, "[Timing]") == 0) { in_timing = 1; in_objects = 0; continue; }
        if (strcmp(line, "[Events]") == 0) { in_timing = 0; in_objects = 0; continue; }
        if (strcmp(line, "[HitObjects]") == 0) { in_timing = 0; in_objects = 1; continue; }

        if (in_timing) {
            if (strncmp(line, "TimingOffset:", 14) == 0) {
                int v;
                if (parse_int(trim(line + 14), &v) == 0) beatmap->globalTimingOffset = v;
            } else if (strncmp(line, "BeatLength:", 12) == 0) {
                double v;
                if (parse_double(trim(line + 12), &v) == 0 && v > 0) beatmap->bpm = 60000.0 / v;
            }
            continue;
        }

        if (!in_objects) {
            if (strncmp(line, "Title:", 6) == 0) {
                strncpy(beatmap->title, trim(line + 6), sizeof(beatmap->title) - 1);
            } else if (strncmp(line, "Artist:", 7) == 0) {
                strncpy(beatmap->artist, trim(line + 7), sizeof(beatmap->artist) - 1);
            } else if (strncmp(line, "Creator:", 8) == 0) {
                strncpy(beatmap->creator, trim(line + 8), sizeof(beatmap->creator) - 1);
            } else if (strncmp(line, "CircleSize:", 11) == 0) {
                double v;
                if (parse_double(trim(line + 11), &v) == 0) beatmap->circleSize = (int)v;
            } else if (strncmp(line, "OverallDifficulty:", 19) == 0) {
                double v;
                if (parse_double(trim(line + 19), &v) == 0) beatmap->approachRate = (int)v;
            } else if (strncmp(line, "HPDrainRate:", 13) == 0) {
                double v;
                if (parse_double(trim(line + 13), &v) == 0) beatmap->hitSound = (int)v;
            } else if (strncmp(line, "AudioFilename:", 14) == 0) {
                strncpy(beatmap->musicPath, trim(line + 14), sizeof(beatmap->musicPath) - 1);
            }
            continue;
        }

        if (line[0] == '\0') continue;

        char copy[OSU_MAX_LINE];
        strncpy(copy, line, sizeof(copy) - 1);
        copy[sizeof(copy) - 1] = '\0';

        char* tok = strtok(copy, ",");
        if (!tok) continue;
        double time;
        if (parse_double(trim(tok), &time) != 0) continue;

        tok = strtok(NULL, ",");
        if (!tok) continue;
        int x;
        if (parse_int(trim(tok), &x) != 0) continue;

        tok = strtok(NULL, ",");
        if (!tok) continue;
        int y;
        if (parse_int(trim(tok), &y) != 0) continue;

        if (beatmap->objectCount >= 512) break;

        OsuHitObject* obj = &beatmap->objects[beatmap->objectCount];
        obj->time = time;
        obj->timingOffset = beatmap->globalTimingOffset;
        obj->x = x;
        obj->y = y;
        obj->type = 0;
        obj->hitsounds = 0;
        obj->combination = 0;
        obj->duration = 0;
        obj->sliderEndX = 0;
        obj->sliderEndY = 0;

        tok = strtok(NULL, ","); /* hit sound */
        if (tok) {
            int hs;
            if (parse_int(trim(tok), &hs) == 0) obj->hitsounds = hs;
        }

        tok = strtok(NULL, ","); /* object params */
        if (tok) {
            int type;
            if (parse_int(trim(tok), &type) == 0) {
                obj->type = type;
                if (type == 1) {
                    beatmap->sliderCount++;
                    /* optional: x,y,duration,sliderSpeed... in later params */
                    tok = strtok(NULL, ","); /* dx,dy or duration */
                    if (tok) {
                        double v;
                        if (parse_double(trim(tok), &v) == 0) obj->duration = v;
                    }
                } else if (type == 2) {
                    beatmap->spinnerCount++;
                } else {
                    beatmap->hitCircleCount++;
                }
            }
        }
        beatmap->objectCount++;
    }

    fclose(f);
    return 0;
}

void osu_beatmap_free(OsuBeatmap* beatmap) {
    (void)beatmap;
}

int osu_beatmap_find_objects_before(const OsuBeatmap* beatmap, double time, int* out_count, int max) {
    int count = 0;
    for (int i = 0; i < 512 && count < max; i++) {
        if (beatmap->objects[i].time <= time)
            count++;
        else
            break;
    }
    if (out_count) *out_count = count;
    return count;
}

double osu_beatmap_effective_time(const OsuBeatmap* beatmap, const OsuHitObject* obj) {
    (void)beatmap;
    return obj->time + obj->timingOffset;
}
