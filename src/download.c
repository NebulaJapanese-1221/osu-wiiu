#include "download.h"
#include "zip.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include <nsysnet/nssl.h>

/* ---- Minimal JSON helpers (flat objects only) ---- */

/* Find "key": and return pointer to the value start, or NULL. */
static const char* json_find_value(const char* json, const char* key) {
    char pattern[128];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    const char* p = strstr(json, pattern);
    if (!p) return NULL;
    p += strlen(pattern);
    while (*p && *p != ':') p++;
    if (*p != ':') return NULL;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    return p;
}

/* Copy a JSON string value (assuming it starts with '"') into out. */
static int json_get_string(const char* json, const char* key, char* out, size_t outLen) {
    const char* p = json_find_value(json, key);
    if (!p || *p != '"') return -1;
    p++;
    size_t i = 0;
    while (*p && *p != '"' && i < outLen - 1) {
        if (*p == '\\' && p[1]) {
            p++;
            switch (*p) {
                case 'n': out[i++] = '\n'; break;
                case 't': out[i++] = '\t'; break;
                case '"': out[i++] = '"'; break;
                case '\\': out[i++] = '\\'; break;
                default: out[i++] = *p; break;
            }
        } else {
            out[i++] = *p;
        }
        p++;
    }
    out[i] = '\0';
    return 0;
}

/* Parse an integer value (assuming digits, optional minus). */
static int json_get_int(const char* json, const char* key, int32_t* out) {
    const char* p = json_find_value(json, key);
    if (!p) return -1;
    char* end;
    long v = strtol(p, &end, 10);
    if (end == p) return -1;
    *out = (int32_t)v;
    return 0;
}

/* ---- HTTPS fetch using Wii U NSSL ---- */

#define HTTP_BUF_SIZE 8192

/* Read all of an NSSL connection into buf (caller manages). Returns bytes read or -1. */
static int nssl_read_all(NSSLConnectionHandle conn, char* buf, int maxLen) {
    int total = 0;
    while (total < maxLen - 1) {
        int32_t got = 0;
        NSSLError err = NSSLRead(conn, buf + total, maxLen - 1 - total, &got);
        if (err != 0) return -1;
        if (got <= 0) break;
        total += got;
    }
    buf[total] = '\0';
    return total;
}

/* Perform a synchronous HTTPS GET for url and return the body in out (caller frees),
   or NULL on failure. Uses NSSL with a self-opened socket. */
static char* https_get(const char* url, int32_t* outStatus) {
    if (outStatus) *outStatus = 0;

    /* Expect url like https://host:port/path */
    if (strncmp(url, "https://", 8) != 0) return NULL;
    const char* rest = url + 8;
    const char* slash = strchr(rest, '/');
    char host[256];
    if (slash) {
        size_t hostLen = slash - rest;
        if (hostLen >= sizeof(host)) return NULL;
        memcpy(host, rest, hostLen);
        host[hostLen] = '\0';
        char* colon = strchr(host, ':');
        if (colon) {
            *colon = '\0';
        }
    } else {
        if (strlen(rest) >= sizeof(host)) return NULL;
        strcpy(host, rest);
    }

    if (NSSLInit() != 0) return NULL;

    NSSLContextHandle ctx = NSSLCreateContext(0);
    if (ctx < 0) return NULL;

    /* Add a system root CA (Baltimore CyberTrust is used by Cloudflare). */
    NSSLAddServerPKI(ctx, NSSL_SERVER_CERT_BALTIMORE_CYBERTRUST_ROOT_CA);

    NSSLConnectionHandle conn = NSSLCreateConnection(ctx, host, (int32_t)strlen(host), 0, 0, 1);
    if (conn < 0) {
        NSSLDestroyContext(ctx);
        return NULL;
    }

    char request[1024];
    const char* path = slash ? slash : "/";
    snprintf(request, sizeof(request),
             "GET %s HTTP/1.1\r\n"
             "Host: %s\r\n"
             "User-Agent: osu-wiiu\r\n"
             "Accept: */*\r\n"
             "Connection: close\r\n\r\n",
             path, host);

    int32_t written = 0;
    if (NSSLWrite(conn, request, (int32_t)strlen(request), &written) != 0 || written <= 0) {
        NSSLDestroyConnection(conn);
        NSSLDestroyContext(ctx);
        return NULL;
    }

    char* body = (char*)malloc(1024 * 1024);
    if (!body) {
        NSSLDestroyConnection(conn);
        NSSLDestroyContext(ctx);
        return NULL;
    }

    int n = nssl_read_all(conn, body, 1024 * 1024);
    if (n <= 0) {
        free(body);
        NSSLDestroyConnection(conn);
        NSSLDestroyContext(ctx);
        return NULL;
    }

    /* Parse status line: HTTP/1.x <code> ... */
    if (outStatus) {
        if (sscanf(body, "HTTP/%*s %d", outStatus) != 1) *outStatus = 0;
    }

    /* Strip headers: find end of headers (blank line). */
    char* bodyStart = strstr(body, "\r\n\r\n");
    if (!bodyStart) bodyStart = strstr(body, "\n\n");
    if (bodyStart) {
        bodyStart += (bodyStart[0] == '\r') ? 4 : 2;
        memmove(body, bodyStart, strlen(bodyStart) + 1);
    }

    NSSLDestroyConnection(conn);
    NSSLDestroyContext(ctx);
    return body;
}

int osu_download_info(uint32_t beatmapset_id, BeatmapInfo* info) {
    if (!info) return -1;
    memset(info, 0, sizeof(*info));

    char url[256];
    snprintf(url, sizeof(url), "https://mirror.hinamizawa.ai/d/%u", beatmapset_id);

    int32_t status = 0;
    char* body = https_get(url, &status);
    if (!body) return -1;
    if (status >= 300 && status < 400) {
        /* follow redirect naively: not implemented for the metadata endpoint */
        free(body);
        return -1;
    }

    int success = 0;
    const char* sv = json_find_value(body, "success");
    if (sv && (*sv == 't' || *sv == '1')) success = 1;
    info->success = success;

    if (json_get_string(body, "download_url", info->download_url, sizeof(info->download_url)) != 0)
        info->download_url[0] = '\0';
    int32_t beatmapId = 0;
    if (json_get_int(body, "beatmapset_id", &beatmapId) != 0)
        beatmapId = (int32_t)beatmapset_id;
    info->beatmapset_id = (uint32_t)beatmapId;
    if (json_get_string(body, "source", info->source, sizeof(info->source)) != 0)
        info->source[0] = '\0';

    free(body);
    return info->success ? 0 : -1;
}

int osu_download_file(const char* url, const char* destPath) {
    if (!url || !destPath) return -1;

    int32_t status = 0;
    char* body = https_get(url, &status);
    if (!body) return -1;
    if (status < 200 || status >= 300) {
        free(body);
        return -1;
    }

    FILE* f = fopen(destPath, "wb");
    if (!f) {
        free(body);
        return -1;
    }
    size_t len = strlen(body);
    size_t written = fwrite(body, 1, len, f);
    fclose(f);
    free(body);

    return (written == len) ? 0 : -1;
}

int osu_download_beatmap_set(uint32_t beatmapset_id, const char* destPath) {
    BeatmapInfo info;
    if (osu_download_info(beatmapset_id, &info) != 0)
        return -1;
    if (!info.download_url[0])
        return -1;

    if (osu_download_file(info.download_url, destPath) != 0)
        return -1;

    /* Try to extract the .osu from the archive (handles .osz zip). If destPath
       is not a zip (e.g. already an .osu), extraction simply fails and we leave it. */
    char osuPath[1024];
    snprintf(osuPath, sizeof(osuPath), "%s.extracted.osu", destPath);
    if (osu_extract_osu_from_zip(destPath, osuPath) == 0) {
        /* replace destPath with the extracted osu */
        FILE* in = fopen(osuPath, "rb");
        FILE* out = fopen(destPath, "wb");
        if (in && out) {
            char buf[4096];
            size_t n;
            while ((n = fread(buf, 1, sizeof(buf), in)) > 0)
                fwrite(buf, 1, n, out);
        }
        if (in) fclose(in);
        if (out) fclose(out);
        remove(osuPath);
        return 0;
    }
    return 0;
}

int osu_extract_osu_from_zip(const char* zipPath, const char* outPath) {
    ZipArchive ar;
    if (zip_open(zipPath, &ar) != 0)
        return -1;
    int r = zip_extract_entry(&ar, ".osu", outPath);
    return r;
}
