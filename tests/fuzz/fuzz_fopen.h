/* Shared helpers for the fopen_s and freopen_s fuzzers: fuzzed modes and
 * names in two private temp. directories, one for the safe function and
 * one for libc fopen/freopen, so both see the same files. See fuzz.h.
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef FUZZ_FOPEN_H
#define FUZZ_FOPEN_H

#include "fuzz.h"
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

static char fo_dir[2][64];

static void fo_clean(void) {
    static const char *const names[] = {"a", "b"};
    char p[96];
    int d, i;
    for (d = 0; d < 2; d++)
        for (i = 0; i < 2; i++) {
            snprintf(p, sizeof(p), "%s/%s", fo_dir[d], names[i]);
            unlink(p);
        }
}

static void fo_cleanup(void) {
    fo_clean();
    rmdir(fo_dir[0]);
    rmdir(fo_dir[1]);
}

static void fo_init(void) {
    int d;
    if (fo_dir[0][0])
        return;
    for (d = 0; d < 2; d++) {
        strcpy(fo_dir[d], "/tmp/safec-fuzz-fopen-XXXXXX");
        if (!mkdtemp(fo_dir[d]))
            abort();
    }
    atexit(fo_cleanup);
}

/* a mode: valid ones, C11 'u' prefixed ones, glibc extensions, or a fuzzed
   string from the mode chars */
static void fo_mode(fuzz_in *in, char *mode, size_t cap) {
    static const char *const modes[] = {
        "r",   "w",   "a",  "r+",  "w+",  "a+",  "rb", "wb",  "ab",
        "rb+", "r+b", "wx", "wbx", "w+x", "uw",  "ua", "uwx", "ur",
        "",    "x",   "q",  "rw",  "re",  "wce", "rm", "w+bx"};
    static const char chars[] = "rwaxbu+tcem";
    size_t i, n;
    if (fuzz_op(in, 4)) {
        const char *m = modes[fuzz_index(in, sizeof(modes) / sizeof(*modes))];
        strcpy(mode, m);
        return;
    }
    n = fuzz_size(in, cap - 1);
    for (i = 0; i < n; i++)
        mode[i] = chars[fuzz_index(in, sizeof(chars) - 1)];
    mode[n] = '\0';
}

/* a name relative to dir d: the files a or b, a missing subdirectory,
   the directory itself, or an empty name */
static unsigned fo_pick(fuzz_in *in) { return fuzz_op(in, 8); }

static const char *fo_name(unsigned pick, int d, char *buf, size_t cap) {
    switch (pick) {
    case 5:
        snprintf(buf, cap, "%s/nodir/c", fo_dir[d]);
        break;
    case 6:
        snprintf(buf, cap, "%s", fo_dir[d]);
        break;
    case 7:
        buf[0] = '\0';
        break;
    default:
        snprintf(buf, cap, "%s/%s", fo_dir[d], pick & 1 ? "b" : "a");
        break;
    }
    return buf;
}

/* both files exist alike, with the same size and permissions */
static void fo_same(unsigned pick) {
    char p0[96], p1[96];
    struct stat s0, s1;
    int r0, r1;
    if (pick >= 5)
        return;
    r0 = stat(fo_name(pick, 0, p0, sizeof(p0)), &s0);
    r1 = stat(fo_name(pick, 1, p1, sizeof(p1)), &s1);
    FUZZ_ASSERT(r0 == r1);
    if (!r0) {
        FUZZ_ASSERT(s0.st_size == s1.st_size);
        FUZZ_ASSERT(s0.st_mode == s1.st_mode);
    }
}

/* the same writes and reads on both streams have the same results */
static void fo_use(fuzz_in *in, FILE *s, FILE *l) {
    char ws[8], rs[2][8];
    size_t n = fuzz_size(in, sizeof(ws)), i;
    int e0, e1;
    for (i = 0; i < n; i++)
        ws[i] = (char)('a' + fuzz_index(in, 26));
    e0 = fwrite(ws, 1, n, s) == n;
    e1 = fwrite(ws, 1, n, l) == n;
    FUZZ_ASSERT(e0 == e1);
    fflush(s);
    fflush(l);
    rewind(s);
    rewind(l);
    e0 = (int)fread(rs[0], 1, sizeof(rs[0]), s);
    e1 = (int)fread(rs[1], 1, sizeof(rs[1]), l);
    FUZZ_ASSERT(e0 == e1);
    FUZZ_ASSERT(!memcmp(rs[0], rs[1], (size_t)e0));
}

#endif /* FUZZ_FOPEN_H */
