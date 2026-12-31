/* Shared helpers for the libFuzzer harnesses in tests/fuzz/.
 *
 * Each tests/fuzz/fuzz_<func>.c decodes the fuzz input into the arguments of
 * one safeclib function (and its siblings), calls it, and checks the result
 * against a model (mostly the libc function), then that nothing outside
 * [dest, dest + dmax) was written. All buffers are malloc'ed with their exact
 * size, so ASan reports any access past them. Arguments are kept within the
 * documented contract: dmax/slen never exceed the allocated size, unless they
 * exceed RSIZE_MAX_* and must be rejected before touching memory. Any
 * sanitizer report or FUZZ_ASSERT failure is then a library bug.
 *
 * make fuzz builds them against src/libsafec-fuzz.a, the library compiled
 * with -fsanitize=fuzzer-no-link,address,undefined.
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef FUZZ_H
#define FUZZ_H

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif
#include "safec.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef SAFECLIB_DISABLE_WCHAR
#include <wchar.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);
#ifdef __cplusplus
}
#endif

/* upper bound of the buffer sizes, to keep each run fast */
#ifndef FUZZ_MAX_SIZE
#define FUZZ_MAX_SIZE 64
#endif

/* aborts, so libFuzzer reports the input as a crash */
#define FUZZ_ASSERT(cond)                                                      \
    do {                                                                       \
        if (!(cond)) {                                                         \
            fprintf(stderr, "%s:%d: FUZZ_ASSERT(%s) failed\n", __FILE__,       \
                    __LINE__, #cond);                                          \
            abort();                                                           \
        }                                                                      \
    } while (0)

/* reads the input front to back; 0 once it is exhausted */
typedef struct {
    const uint8_t *data;
    size_t size;
} fuzz_in;

static inline int fuzz_more(const fuzz_in *in) { return in->size > 0; }

static inline uint8_t fuzz_u8(fuzz_in *in) {
    if (!in->size)
        return 0;
    in->size--;
    return *in->data++;
}

static inline uint16_t fuzz_u16(fuzz_in *in) {
    uint16_t v = fuzz_u8(in);
    return (uint16_t)(v | (uint16_t)(fuzz_u8(in) << 8));
}

static inline uint32_t fuzz_u32(fuzz_in *in) {
    uint32_t v = fuzz_u16(in);
    return v | ((uint32_t)fuzz_u16(in) << 16);
}

static inline int fuzz_bool(fuzz_in *in) { return fuzz_u8(in) & 1; }

/* index in [0, n), 0 for n == 0 */
static inline size_t fuzz_index(fuzz_in *in, size_t n) {
    return n ? fuzz_u16(in) % n : 0;
}

/* size in [0, max] */
static inline size_t fuzz_size(fuzz_in *in, size_t max) {
    return fuzz_u8(in) % (max + 1);
}

/* the operation selector */
static inline unsigned fuzz_op(fuzz_in *in, unsigned nops) {
    return fuzz_u8(in) % nops;
}

/* A dmax for a buffer of size elements: mostly size, else smaller, 0, or
   rmax + 1, which must be rejected before any access. */
static inline rsize_t fuzz_dmax(fuzz_in *in, size_t size, rsize_t rmax) {
    switch (fuzz_op(in, 8)) {
    case 0:
        return 0;
    case 1:
        return rmax + 1;
    case 2:
    case 3:
        return fuzz_index(in, size + 1);
    default:
        return size;
    }
}

/* Mostly chars from a small alphabet with NUL, whitespace, delimiters,
   both cases, digits, UTF-8 lead and continuation bytes, so that matches,
   delimiters and multibyte sequences are likely. Else a raw byte. */
static inline char fuzz_char(fuzz_in *in) {
    static const char alpha[] = "\0\0 \t,.aAbBzZ09_-"
                                "\x7f\x80\xbf\xc3\xa4\xe2\x82\xac\xf0\x9f\xff";
    uint8_t c = fuzz_u8(in);
    if (c < 0xe0)
        return alpha[c % (sizeof(alpha) - 1)];
    return (char)fuzz_u8(in);
}

/* malloc exactly n bytes (n == 0 too), filled with fuzz_char()s. With
   terminate and n > 0 the last byte is NUL, else the buffer may be
   unterminated. */
static inline char *fuzz_str(fuzz_in *in, size_t n, int terminate) {
    char *p = (char *)malloc(n);
    size_t i;
    if (!p)
        abort();
    for (i = 0; i < n; i++)
        p[i] = fuzz_char(in);
    if (terminate && n)
        p[n - 1] = '\0';
    return p;
}

/* malloc exactly n bytes of raw fuzz input (for the mem* functions) */
static inline uint8_t *fuzz_mem(fuzz_in *in, size_t n) {
    uint8_t *p = (uint8_t *)malloc(n);
    size_t i;
    if (!p)
        abort();
    for (i = 0; i < n; i++)
        p[i] = fuzz_u8(in);
    return p;
}

/* a copy of n bytes, to check later which bytes a call changed */
static inline void *fuzz_dup(const void *p, size_t n) {
    void *q = malloc(n);
    if (!q)
        abort();
    if (n)
        memcpy(q, p, n);
    return q;
}

/* bytes [from, to) of cur must equal orig: nothing written past dmax */
#define FUZZ_ASSERT_UNCHANGED(orig, cur, from, to)                             \
    do {                                                                       \
        size_t _from = (from), _to = (to);                                     \
        if (_from < _to)                                                       \
            FUZZ_ASSERT(!memcmp((const char *)(orig) + _from,                  \
                                (const char *)(cur) + _from, _to - _from));    \
    } while (0)

#ifndef SAFECLIB_DISABLE_WCHAR
/* Mostly small, ASCII, Latin-1, combining, case-folding, surrogate, and
   beyond-Unicode code points, else a raw 32 bit value. */
static inline wchar_t fuzz_wchar(fuzz_in *in) {
    static const uint32_t alpha[] = {
        0,      0,      ' ',     '\t',    ',',      'a',      'A',
        'z',    'Z',    '0',     0xdf,    0xc4,     0xe4,     0x130,
        0x131,  0x301,  0x3a3,   0x3c2,   0x1e9e,   0xd800,   0xdc00,
        0xfb00, 0xfffd, 0x10000, 0x1f600, 0x10ffff, 0x110000, 0x7fffffff};
    uint8_t c = fuzz_u8(in);
    if (c < 0xe0)
        return (wchar_t)alpha[c % (sizeof(alpha) / sizeof(*alpha))];
    return (wchar_t)fuzz_u32(in);
}

/* malloc exactly n wchar_t's (n == 0 too), like fuzz_str() */
static inline wchar_t *fuzz_wcs(fuzz_in *in, size_t n, int terminate) {
    wchar_t *p = (wchar_t *)malloc(n * sizeof(wchar_t));
    size_t i;
    if (!p)
        abort();
    for (i = 0; i < n; i++)
        p[i] = fuzz_wchar(in);
    if (terminate && n)
        p[n - 1] = L'\0';
    return p;
}
#endif

/* Constraint violations are expected: ignore them instead of aborting. */
static inline void fuzz_init(void) {
    static int done;
    if (!done) {
        set_str_constraint_handler_s(ignore_handler_s);
        set_mem_constraint_handler_s(ignore_handler_s);
        done = 1;
    }
}

#endif /* FUZZ_H */
