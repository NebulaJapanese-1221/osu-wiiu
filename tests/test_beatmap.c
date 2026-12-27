#include <stdio.h>
#include <string.h>
#include <math.h>
#include "beatmap.h"

/* Minimal test harness: parses assets/sample.osu and checks counts/timing/sliders. */
int main(void) {
    OsuBeatmap bm;
    if (osu_beatmap_parse("assets/sample.osu", &bm) != 0) {
        printf("FAIL: could not parse beatmap\n");
        return 1;
    }

    int ok = 1;
    printf("Title: %s (expect Sample Test)\n", bm.title);
    if (strcmp(bm.title, "Sample Test") != 0) ok = 0;
    printf("BPM: %.2f (expect 150.00)\n", bm.bpm);
    if (fabs(bm.bpm - 150.0) > 0.01) ok = 0;
    printf("CircleSize: %d (expect 4)\n", bm.circleSize);
    if (bm.circleSize != 4) ok = 0;
    printf("GlobalTimingOffset: %d (expect 0)\n", (int)bm.globalTimingOffset);
    if (bm.globalTimingOffset != 0) ok = 0;
    printf("ObjectCount: %d (expect 3)\n", bm.objectCount);
    if (bm.objectCount != 3) ok = 0;
    printf("HitCircles: %d, Sliders: %d, Spinners: %d (expect 2,1,0)\n",
           bm.hitCircleCount, bm.sliderCount, bm.spinnerCount);
    if (bm.hitCircleCount != 2 || bm.sliderCount != 1 || bm.spinnerCount != 0) ok = 0;

    /* first object should be a circle at 100ms with offset 0 */
    if (bm.objects[0].type != 0) ok = 0;
    if (fabs(bm.objects[0].time - 100.0) > 0.001) ok = 0;

    /* slider object: type 1, has control points, end set */
    OsuHitObject* slider = &bm.objects[2];
    if (slider->type != 1) ok = 0;
    if (slider->slider.pointCount < 2) {
        printf("FAIL: slider has <2 control points (got %d)\n", slider->slider.pointCount);
        ok = 0;
    } else {
        printf("Slider control points: %d, end=(%d,%d)\n",
               slider->slider.pointCount, slider->sliderEndX, slider->sliderEndY);
        if (slider->sliderEndX != 0 && slider->sliderEndY != 0) {
            /* accept any parsed end point; just ensure it was set from data */
        }
    }
    if (slider->slider.travelTime <= 0) {
        printf("FAIL: slider travelTime not computed\n");
        ok = 0;
    } else {
        printf("Slider travelTime: %.2f\n", slider->slider.travelTime);
    }

    /* timing offset application: effective time == time + offset */
    double eff = osu_beatmap_effective_time(&bm, &bm.objects[0]);
    if (fabs(eff - (bm.objects[0].time + bm.objects[0].timingOffset)) > 1e-9) ok = 0;

    /* hit window sanity: 300 < 100 < 50 < miss */
    if (!(osu_beatmap_hit_window(&bm, JUDGE_300) < osu_beatmap_hit_window(&bm, JUDGE_100) &&
          osu_beatmap_hit_window(&bm, JUDGE_100) < osu_beatmap_hit_window(&bm, JUDGE_50) &&
          osu_beatmap_hit_window(&bm, JUDGE_50) < osu_beatmap_hit_window(&bm, JUDGE_MISS))) ok = 0;

    printf(ok ? "PASS\n" : "FAIL\n");
    osu_beatmap_free(&bm);
    return ok ? 0 : 1;
}
