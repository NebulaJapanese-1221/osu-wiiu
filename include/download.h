#ifndef DOWNLOAD_H
#define DOWNLOAD_H

#include <stdint.h>

typedef struct {
    int success;
    char download_url[1024];
    uint32_t beatmapset_id;
    char source[64];
} BeatmapInfo;

/* Fetch beatmap metadata JSON from the hinamizawa mirror for a beatmapset id.
   Returns 0 on success and fills info. */
int osu_download_info(uint32_t beatmapset_id, BeatmapInfo* info);

/* Download the actual beatmap set (from info->download_url) to destPath.
   Returns 0 on success. */
int osu_download_file(const char* url, const char* destPath);

/* High-level: fetch metadata for a beatmapset id, then download the set archive
   to destPath. Returns 0 on success. The downloaded file is typically an .osz
   (zip); extraction is not performed here. */
int osu_download_beatmap_set(uint32_t beatmapset_id, const char* destPath);

/* Extract the first .osu from a zip/osz archive at zipPath to outPath.
   Returns 0 on success. */
int osu_extract_osu_from_zip(const char* zipPath, const char* outPath);

#endif
