// Games that never show up on Discord: sdmc:/config/switchrpc_hidden.txt, one title ID (hex) per line.
// Written by the app and the overlay, read by the sysmodule every poll. Not in switchrpc.ini: saving a
// setting writes that file anew with the known keys only.
// Plain C, also included from C++ (the overlay and the sysmodule).
#pragma once

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#define HIDDEN_PATH "sdmc:/config/switchrpc_hidden.txt"
#define HIDDEN_MAX  512
#define HIDDEN_HOMEBREW 0x010000000000100DULL  // stands for hbmenu and every .nro

// A Switch 2 title (04...) and its Switch 1 version (0100...) are the same game.
static inline uint64_t hidden_key(uint64_t id) {
    return (id >> 56) == 0x04 ? (id & 0x00FFFFFFFFFFFFFFULL) | 0x0100000000000000ULL : id;
}

// Reads the next title ID of the list, skipping other lines; 0 at its end.
static inline uint64_t hidden_next(FILE *f) {
    char line[64];
    while (fgets(line, sizeof(line), f)) {
        uint64_t id = strtoull(line, NULL, 16);
        if (id >> 56) return id;  // every title ID has all 16 digits
    }
    return 0;
}

static inline bool hidden_has(uint64_t id) {
    FILE *f = id ? fopen(HIDDEN_PATH, "r") : NULL;
    if (!f) return false;
    uint64_t other;
    while ((other = hidden_next(f)) != 0 && hidden_key(other) != hidden_key(id)) {}
    fclose(f);
    return other != 0;
}

// Adds a game to the list or takes it off; false if the list can't be written or is full.
static inline bool hidden_set(uint64_t id, bool hide) {
    static uint64_t ids[HIDDEN_MAX];
    int n = 0;
    FILE *f = fopen(HIDDEN_PATH, "r");
    if (f) {
        uint64_t other;
        while (n < HIDDEN_MAX && (other = hidden_next(f)) != 0)
            if (hidden_key(other) != hidden_key(id)) ids[n++] = other;
        fclose(f);
    } else if (errno != ENOENT) {
        return false;  // the list is there but can't be read: don't lose it
    }
    if (hide) {
        if (n == HIDDEN_MAX) return false;
        ids[n++] = id;
    }
    mkdir("sdmc:/config", 0777);
    f = fopen(HIDDEN_PATH, "w");
    if (!f) return false;
    bool ok = true;
    for (int i = 0; i < n; i++)
        ok = fprintf(f, "%016llX\n", (unsigned long long)ids[i]) > 0 && ok;
    return fclose(f) == 0 && ok;
}
