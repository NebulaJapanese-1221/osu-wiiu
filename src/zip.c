#include "zip.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <zlib.h>

#pragma pack(push, 1)
typedef struct {
    char signature[4];   /* PK\x03\x04 local file header */
    uint16_t version;
    uint16_t flags;
    uint16_t method;
    uint16_t modTime;
    uint16_t modDate;
    uint32_t crc32;
    uint32_t compSize;
    uint32_t uncompSize;
    uint16_t nameLen;
    uint16_t extraLen;
} ZipLocalHeader;

typedef struct {
    char signature[4];   /* PK\x01\x02 central directory */
    uint16_t versionMadeBy;
    uint16_t versionNeeded;
    uint16_t flags;
    uint16_t method;
    uint16_t modTime;
    uint16_t modDate;
    uint32_t crc32;
    uint32_t compSize;
    uint32_t uncompSize;
    uint16_t nameLen;
    uint16_t extraLen;
    uint16_t commentLen;
    uint16_t diskStart;
    uint16_t intAttr;
    uint32_t extAttr;
    uint32_t localOffset;
} ZipCentralEntry;
#pragma pack(pop)

int zip_open(const char* path, ZipArchive* archive) {
    memset(archive, 0, sizeof(*archive));
    strncpy(archive->path, path, sizeof(archive->path) - 1);

    FILE* f = fopen(path, "rb");
    if (!f) return -1;

    /* Read the end of central directory record to find the central directory offset. */
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
    long fileSize = ftell(f);
    if (fileSize < 22) { fclose(f); return -1; }

    uint8_t eocd[22];
    long searchFrom = fileSize - 22;
    /* zip may have trailing comment; scan back for the signature */
    int found = 0;
    long eocdPos = 0;
    for (long pos = fileSize - 22; pos >= 0 && pos > fileSize - 22 - 65536; pos--) {
        if (fseek(f, pos, SEEK_SET) == 0 && fread(eocd, 1, 22, f) == 22) {
            if (memcmp(eocd, "PK\x05\x06", 4) == 0) {
                eocdPos = pos;
                found = 1;
                break;
            }
        }
    }
    if (!found) { fclose(f); return -1; }

    uint16_t entryCount;
    uint32_t cdOffset;
    memcpy(&entryCount, eocd + 10, 2);
    memcpy(&cdOffset, eocd + 16, 4);

    if (fseek(f, cdOffset, SEEK_SET) != 0) { fclose(f); return -1; }

    uint8_t cdBuf[46];
    for (int i = 0; i < entryCount && archive->count < 256; i++) {
        if (fread(cdBuf, 1, 46, f) != 46) break;
        if (memcmp(cdBuf, "PK\x01\x02", 4) != 0) break;

        ZipCentralEntry ce;
        memcpy(&ce, cdBuf, 46);
        /* read the name */
        char name[256];
        if (fread(name, 1, ce.nameLen, f) != ce.nameLen) break;
        name[ce.nameLen] = '\0';

        ZipEntry* e = &archive->entries[archive->count];
        memset(e, 0, sizeof(*e));
        strncpy(e->entryName, name, sizeof(e->entryName) - 1);
        e->method = ce.method;
        e->compSize = ce.compSize;
        e->uncompSize = ce.uncompSize;
        e->offset = ce.localOffset;
        archive->count++;
    }

    fclose(f);
    return 0;
}

void zip_close(ZipArchive* archive) {
    (void)archive;
}

/* Read a local file header for a given central offset to get the data offset. */
static int get_local_data_offset(const char* path, uint32_t localOffset, uint32_t* dataOffset, uint16_t* method) {
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    if (fseek(f, localOffset, SEEK_SET) != 0) { fclose(f); return -1; }
    uint8_t lh[30];
    if (fread(lh, 1, 30, f) != 30) { fclose(f); return -1; }
    if (memcmp(lh, "PK\x03\x04", 4) != 0) { fclose(f); return -1; }
    uint16_t nameLen, extraLen;
    memcpy(&nameLen, lh + 26, 2);
    memcpy(&extraLen, lh + 28, 2);
    memcpy(method, lh + 8, 2);
    *dataOffset = localOffset + 30 + nameLen + extraLen;
    fclose(f);
    return 0;
}

int zip_extract_entry(const ZipArchive* archive, const char* nameSubstr, const char* outPath) {
    /* find matching entry */
    int idx = -1;
    for (int i = 0; i < archive->count; i++) {
        if (strstr(archive->entries[i].entryName, nameSubstr)) {
            idx = i;
            break;
        }
    }
    if (idx < 0) return -1;

    const ZipEntry* e = &archive->entries[idx];
    uint32_t dataOffset;
    uint16_t method;
    if (get_local_data_offset(archive->path, e->offset, &dataOffset, &method) != 0)
        return -1;

    FILE* f = fopen(archive->path, "rb");
    if (!f) return -1;
    if (fseek(f, dataOffset, SEEK_SET) != 0) { fclose(f); return -1; }

    FILE* out = fopen(outPath, "wb");
    if (!out) { fclose(f); return -1; }

    if (method == 0) {
        uint8_t buf[8192];
        uint32_t remaining = e->compSize;
        while (remaining > 0) {
            size_t toRead = remaining < sizeof(buf) ? remaining : sizeof(buf);
            size_t rd = fread(buf, 1, toRead, f);
            if (rd == 0) break;
            fwrite(buf, 1, rd, out);
            remaining -= rd;
        }
    } else if (method == 8) {
        z_stream zs;
        memset(&zs, 0, sizeof(zs));
        uint8_t* inBuf = (uint8_t*)malloc(e->compSize ? e->compSize : 1);
        zs.next_in = inBuf;
        zs.avail_in = (uInt)e->compSize;
        if (fseek(f, dataOffset, SEEK_SET) != 0) { free(inBuf); fclose(out); fclose(f); return -1; }
        fread(inBuf, 1, e->compSize, f);

        uint8_t outBuf[8192];
        if (inflateInit2(&zs, -MAX_WBITS) == Z_OK) { /* raw deflate, no zlib wrapper */
            int ret = Z_OK;
            while (ret == Z_OK || ret == Z_STREAM_END) {
                zs.next_out = outBuf;
                zs.avail_out = sizeof(outBuf);
                ret = inflate(&zs, Z_NO_FLUSH);
                size_t produced = sizeof(outBuf) - zs.avail_out;
                if (produced > 0) fwrite(outBuf, 1, produced, out);
                if (ret == Z_STREAM_END) break;
                if (ret != Z_OK) break;
            }
            inflateEnd(&zs);
        }
        free(inBuf);
    } else {
        fclose(out);
        fclose(f);
        return -1;
    }

    fclose(out);
    fclose(f);
    return 0;
}
