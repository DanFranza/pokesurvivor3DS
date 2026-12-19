#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <unistd.h>
#include <errno.h>
#include "save_schema.h"
namespace SaveIO {
static constexpr uint32_t MAGIC = 0x50533344u;
static constexpr uint32_t VERSION = 2;
struct Header { char magic[8]; uint32_t version, bytes, crc, dex, tms, reserved; };
enum Result { Missing, Loaded, Migrated, Corrupt, Future, IOError };
inline uint32_t crc32(const void* ptr, size_t n) {
    uint32_t c = ~0u; const uint8_t* b = static_cast<const uint8_t*>(ptr);
    for (size_t i = 0; i < n; ++i) { c ^= b[i]; for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1))); }
    return ~c;
}
inline Result read(const char* path, Save& dst) {
    FILE* f = fopen(path, "rb"); if (!f) return errno == ENOENT ? Missing : IOError;
    if (fseek(f, 0, SEEK_END)) { fclose(f); return IOError; }
    long size = ftell(f); rewind(f);
    Header h = {}; size_t got = fread(&h, 1, sizeof h, f); rewind(f);
    if (got >= 8 && !memcmp(h.magic, "PS3SAVE2", 8)) {
        if (h.version > VERSION || h.dex > DEX_N || h.tms > NTM) { fclose(f); return Future; }
        if (h.version != VERSION || h.bytes > sizeof(Save) || h.bytes < offsetof(Save, ptmExtra)
            || size != (long)(sizeof h + h.bytes)) { fclose(f); return Corrupt; }
        memset(&dst, 0, sizeof dst); fseek(f, sizeof h, SEEK_SET);
        bool ok = fread(&dst, 1, h.bytes, f) == h.bytes; fclose(f);
        return ok && dst.magic == MAGIC && crc32(&dst, h.bytes) == h.crc ? Loaded : Corrupt;
    }
    // Buffers live in static storage, never on the small Old 3DS thread stack.
    static union { SavePublished published; SaveLegacy legacy; } old;
    memset(&old, 0, sizeof old); memset(&dst, 0, sizeof dst);
    Result r = Corrupt;
    if (size == (long)sizeof(SavePublished)) {
        if (fread(&old.published, 1, sizeof old.published, f) == sizeof old.published && old.published.magic == MAGIC) {
            migrateSave(dst, old.published); r = Migrated;
        }
    } else if (size >= (long)(offsetof(SaveLegacy, vol) + sizeof(float)) && size <= (long)sizeof(SaveLegacy)) {
        // Historical releases append fields; accept only actual field boundaries.
        const size_t ends[] = {offsetof(SaveLegacy, seed), offsetof(SaveLegacy, nick), offsetof(SaveLegacy, bigUI),
            offsetof(SaveLegacy, candy), offsetof(SaveLegacy, favoriteMon), offsetof(SaveLegacy, musicChoice) + 1,
            offsetof(SaveLegacy, ptmHi), sizeof(SaveLegacy)};
        bool boundary = false; for (size_t e : ends) if (size == (long)e || size == (long)((e + 7) & ~size_t(7))) boundary = true;
        if (boundary && fread(&old.legacy, 1, size, f) == (size_t)size && old.legacy.magic == MAGIC) {
            migrateSave(dst, old.legacy); r = Migrated;
        }
    }
    fclose(f); return r;
}
inline bool write(const char* path, const Save& src, bool rotatePrimary) {
    char tmp[256], bak[256];
    if (snprintf(tmp, sizeof tmp, "%s.tmp", path) >= (int)sizeof tmp || snprintf(bak, sizeof bak, "%s.bak", path) >= (int)sizeof bak) return false;
    Header h = {{'P','S','3','S','A','V','E','2'}, VERSION, sizeof(Save), crc32(&src, sizeof src), DEX_N, NTM, 0};
    FILE* f = fopen(tmp, "wb"); if (!f) return false;
    bool ok = fwrite(&h, 1, sizeof h, f) == sizeof h && fwrite(&src, 1, sizeof src, f) == sizeof src;
    if (fflush(f)) ok = false;
    // libctru may not implement fsync; an explicit failure other than unsupported is real.
    if (ok && fsync(fileno(f)) && errno != ENOSYS && errno != EINVAL) ok = false;
    if (fclose(f)) ok = false;
    if (!ok) { remove(tmp); return false; }
    if (rotatePrimary) {
        // FAT's rename implementation does not replace an existing destination.
        if (remove(bak) && errno != ENOENT) { remove(tmp); return false; }
        if (rename(path, bak) && errno != ENOENT) { remove(tmp); return false; }
    } else if (remove(path) && errno != ENOENT) { remove(tmp); return false; }
    if (rename(tmp, path)) {
        if (rotatePrimary) rename(bak, path);
        return false;
    }
    return true;
}
}
