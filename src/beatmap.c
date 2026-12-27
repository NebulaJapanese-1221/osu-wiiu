#include "beatmap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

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

/* parse a comma-separated point like "x,y" into out */
static int parse_xy(const char* s, int* x, int* y) {
    char* end;
    long vx = strtol(s, &end, 10);
    if (end == s) return -1;
    if (*end != ',') return -1;
    long vy = strtol(end + 1, &end, 10);
    if (end == s) return -1; /* no-op guard, reached only on odd input */
    if (*end != '\0' && !isspace((unsigned char)*end) && *end != '/') return -1;
    *x = (int)vx;
    *y = (int)vy;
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
    int pendingCircleSize = 0;
    int pendingApproachRate = 0;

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
            } else {
                /* real .osu timing rows: "<ms>,<beatLength>,<track>,..." -> first field ms, second beatLength */
                char copy[OSU_MAX_LINE];
                strncpy(copy, line, sizeof(copy) - 1);
                copy[sizeof(copy) - 1] = '\0';
                char* t = strtok(copy, ",");
                if (t) {
                    double beatLen;
                    char* t2 = strtok(NULL, ",");
                    if (t2 && parse_double(trim(t2), &beatLen) == 0 && beatLen > 0)
                        beatmap->bpm = 60000.0 / beatLen;
                }
            }
            continue;
        }

        if (strcmp(line, "[CircleSize]") == 0) { pendingCircleSize = 1; continue; }
        if (strcmp(line, "[ApproachRate]") == 0) { pendingApproachRate = 1; continue; }
        if (strncmp(line, "[", 1) == 0) { /* other section: flush pending */ pendingCircleSize = pendingApproachRate = 0; in_timing = 0; in_objects = 0; continue; }

        if (pendingCircleSize) {
            double v;
            if (parse_double(trim(line), &v) == 0) beatmap->circleSize = (int)v;
            pendingCircleSize = 0;
            continue;
        }
        if (pendingApproachRate) {
            double v;
            if (parse_double(trim(line), &v) == 0) beatmap->approachRate = (int)v;
            pendingApproachRate = 0;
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
            } else if (strncmp(line, "ApproachRate:", 14) == 0) {
                double v;
                if (parse_double(trim(line + 14), &v) == 0) beatmap->approachRate = (int)v;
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

        /* .osu HitObjects order: x,y,time,type,hitsound,params */
        char* tok = strtok(copy, ",");
        if (!tok) continue;
        int x;
        if (parse_int(trim(tok), &x) != 0) continue;

        tok = strtok(NULL, ",");
        if (!tok) continue;
        int y;
        if (parse_int(trim(tok), &y) != 0) continue;

        tok = strtok(NULL, ",");
        if (!tok) continue;
        double time;
        if (parse_double(trim(tok), &time) != 0) continue;

        tok = strtok(NULL, ","); /* type */
        if (!tok) continue;
        int type;
        if (parse_int(trim(tok), &type) != 0) continue;

        tok = strtok(NULL, ","); /* hit sound */
        int hs = 0;
        if (tok) parse_int(trim(tok), &hs);

        tok = strtok(NULL, ","); /* object params: duration,slideID,points... */
        if (beatmap->objectCount >= 512) break;

        OsuHitObject* obj = &beatmap->objects[beatmap->objectCount];
        memset(obj, 0, sizeof(*obj));
        obj->time = time;
        obj->timingOffset = beatmap->globalTimingOffset;
        obj->x = x;
        obj->y = y;
        obj->type = type;
        obj->hitsounds = hs;
        obj->sliderEndX = 0;
        obj->sliderEndY = 0;

        if (type == 1) {
            beatmap->sliderCount++;
            double dur = 0;
            if (tok) parse_double(trim(tok), &dur); /* duration */
            obj->duration = dur;
            tok = strtok(NULL, ","); /* slideID, skip */
            int pc = 0;
            while (tok && pc < OSU_MAX_CONTROL_POINTS) {
                fprintf(stderr, "DBG tok=[%s]\n", tok);
                if (parse_xy(trim(tok), &obj->slider.points[pc].x, &obj->slider.points[pc].y) == 0)
                    pc++;
                tok = strtok(NULL, ",");
            }
            fprintf(stderr, "DBG slider pc=%d lasttok=%s\n", pc, tok?tok:"(null)");
            obj->slider.pointCount = pc;
            if (pc > 0) {
                obj->sliderEndX = obj->slider.points[pc - 1].x;
                obj->sliderEndY = obj->slider.points[pc - 1].y;
            }
            double length = 0.0;
            for (int i = 1; i < pc; i++) {
                double dx = obj->slider.points[i].x - obj->slider.points[i - 1].x;
                double dy = obj->slider.points[i].y - obj->slider.points[i - 1].y;
                length += sqrt(dx * dx + dy * dy);
            }
            if (length > 0) obj->slider.travelTime = (dur > 0 ? dur : length);
            else obj->slider.travelTime = 0;
        } else if (type == 2) {
            beatmap->spinnerCount++;
        } else {
            beatmap->hitCircleCount++;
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

/* Hit window in seconds for a given judgement. osu! standard ms:
   300: 50ms, 100: 100ms, 50: 150ms, miss: 180ms (approx). */
double osu_beatmap_hit_window(const OsuBeatmap* beatmap, int judge) {
    (void)beatmap;
    switch (judge) {
        case JUDGE_300: return 0.050;
        case JUDGE_100: return 0.100;
        case JUDGE_50:  return 0.150;
        case JUDGE_MISS: return 0.180;
    }
    return 0.180;
}

/* Slider progress 0..1 at absolute song time (obj->time already includes offset). */
double osu_beatmap_slider_progress(const OsuBeatmap* beatmap, const OsuHitObject* obj, double time) {
    (void)beatmap;
    double start = obj->time + obj->timingOffset;
    double dur = obj->slider.travelTime > 0 ? obj->slider.travelTime : (obj->duration > 0 ? obj->duration : 1.0);
    double t = time - start;
    if (t <= 0) return 0.0;
    if (t >= dur) return 1.0;
    return t / dur;
}

/* Returns 1 if the slider's end hit falls within its travel window, else 0.
   Callers should combine with their own judgement timing. */
int osu_beatmap_slider_hit(const OsuBeatmap* beatmap, const OsuHitObject* obj, double time) {
    (void)beatmap;
    double start = obj->time + obj->timingOffset;
    double dur = obj->slider.travelTime > 0 ? obj->slider.travelTime : (obj->duration > 0 ? obj->duration : 1.0);
    double end = start + dur;
    double window = osu_beatmap_hit_window(beatmap, JUDGE_300);
    return (time >= end - window && time <= end + window);
}
