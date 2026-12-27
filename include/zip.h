#ifndef ZIP_H
#define ZIP_H

#include <stdint.h>

typedef struct {
    char entryName[256];
    uint32_t offset;
    uint32_t compSize;
    uint32_t uncompSize;
    int method; /* 0=store, 8=deflate */
} ZipEntry;

typedef struct {
    ZipEntry entries[256];
    int count;
    char path[512]; /* archive path, needed to seek into the file */
} ZipArchive;

/* Open a zip/osz file and read its central directory. Returns 0 on success. */
int zip_open(const char* path, ZipArchive* archive);
void zip_close(ZipArchive* archive);

/* Extract an entry by name substring match (e.g. ".osu") to outPath.
   Returns 0 on success, -1 if not found or error. */
int zip_extract_entry(const ZipArchive* archive, const char* nameSubstr, const char* outPath);

#endif
