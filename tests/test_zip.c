#include <stdio.h>
#include <string.h>
#include "zip.h"

int main(void) {
    ZipArchive ar;
    if (zip_open("/tmp/test.osz", &ar) != 0) {
        printf("FAIL: zip_open\n");
        return 1;
    }
    printf("entries: %d\n", ar.count);
    for (int i = 0; i < ar.count; i++)
        printf("  [%d] %s (method=%u comp=%u uncomp=%u)\n", i, ar.entries[i].entryName,
               ar.entries[i].method, ar.entries[i].compSize, ar.entries[i].uncompSize);

    if (zip_extract_entry(&ar, ".osu", "/tmp/test.osu.out") != 0) {
        printf("FAIL: extract .osu\n");
        return 1;
    }
    printf("extracted .osu:\n---\n");
    FILE* f = fopen("/tmp/test.osu.out", "r");
    char buf[256];
    while (f && fgets(buf, sizeof(buf), f)) fputs(buf, stdout);
    if (f) fclose(f);
    printf("---\n");

    /* verify content has the title */
    f = fopen("/tmp/test.osu.out", "r");
    char content[1024] = {0};
    size_t n = f ? fread(content, 1, sizeof(content) - 1, f) : 0;
    if (f) fclose(f);
    content[n] = '\0';
    int ok = (n > 0 && strstr(content, "Zip Test") != NULL);
    printf(ok ? "PASS\n" : "FAIL: content mismatch\n");
    return ok ? 0 : 1;
}
