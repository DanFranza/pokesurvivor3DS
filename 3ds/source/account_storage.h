#pragma once
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string>
#include <sys/stat.h>
#include <errno.h>
#include <stdint.h>
#include <stddef.h>

namespace AccountStorage {
template<class S> bool writeChecked(const char* path, const S& value, bool exclusive = false) {
    int fd = open(path, O_WRONLY | O_CREAT | (exclusive ? O_EXCL : O_TRUNC), 0666);
    if (fd < 0) return false;
    FILE* f = fdopen(fd, "wb");
    if (!f) { close(fd); remove(path); return false; }
    bool ok = fwrite(&value, sizeof value, 1, f) == 1;
    if (fflush(f) != 0) ok = false;
    if (fclose(f) != 0) ok = false;
    if (!ok) remove(path);
    return ok;
}
inline std::string rollbackPath(const char* active) { return std::string(active) + ".cloud-rollback"; }
template<class S> bool validFile(const char* path, uint32_t magic) {
    // Never put the 50 KiB save structure on the Old 3DS main-thread stack.
    static_assert(offsetof(S, magic) == 0, "Save header must stay first");
    uint32_t stored = 0;
    FILE* f = fopen(path, "rb"); if (!f) return false;
    bool ok = fseek(f, 0, SEEK_END) == 0;
    long size = ftell(f); rewind(f);
    ok = ok && size >= (long)sizeof(S) && fread(&stored, sizeof stored, 1, f) == 1 && stored == magic;
    fclose(f); return ok;
}
template<class S> bool recover(const char* active, uint32_t magic) {
    std::string rollback = rollbackPath(active);
    if (!validFile<S>(rollback.c_str(), magic)) return false;
    if (validFile<S>(active, magic)) { remove(rollback.c_str()); return true; }
    struct stat st;
    if (stat(active, &st) == 0) {
        if (!S_ISREG(st.st_mode) || remove(active) != 0) return false;
    } else if (errno != ENOENT) return false;
    return rename(rollback.c_str(), active) == 0;
}
template<class S> bool publish(S& current, const S& candidate, const char* active, const char* backup, const char* pending) {
    // The 3DS archive driver can implement replacement by deleting the target.
    // Always rename to an absent path instead, retaining a recovery checkpoint
    // until the new active save has been installed.
    std::string rollback = rollbackPath(active);
    struct stat st;
    if (stat(rollback.c_str(), &st) == 0 || errno != ENOENT) return false;
    if (!writeChecked(backup, current, true)) return false;
    if (!writeChecked(pending, candidate)) return false;
    if (stat(active, &st) == 0) {
        if (!S_ISREG(st.st_mode) || rename(active, rollback.c_str()) != 0) { remove(pending); return false; }
    } else if (errno != ENOENT || !writeChecked(rollback.c_str(), current, true)) { remove(pending); return false; }
    if (rename(pending, active) != 0) {
        // On failure, keep the checkpoint if restoration also fails. saveLoad
        // retries recovery on the next launch; the permanent backup also stays.
        rename(rollback.c_str(), active); remove(pending); return false;
    }
    current = candidate;
    remove(rollback.c_str());
    return true;
}
}
