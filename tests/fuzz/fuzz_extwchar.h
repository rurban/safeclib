/* Shared helpers for the libFuzzer harnesses of the wide string extensions
 * in src/extwchar/, see fuzz.h.
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef FUZZ_EXTWCHAR_H
#define FUZZ_EXTWCHAR_H

#include "fuzz.h"

#ifndef SAFECLIB_DISABLE_WCHAR
#include <wctype.h>

/* bytes of n wchar_t's */
#define FUZZ_WSZ(n) ((n) * sizeof(wchar_t))

static inline int fuzz_sgn(long long v) { return (v > 0) - (v < 0); }

/* the length of s, at most n */
static inline size_t fuzz_wcsnlen(const wchar_t *s, size_t n) {
    size_t i;
    for (i = 0; i < n && s[i]; i++)
        ;
    return i;
}

/* The bounded comparison of wcsncmp_s(): the sign of the first difference
   or NUL within dmax, smax and count elements, 0 when a bound is reached
   first. wchar_t compares signed. */
static inline int fuzz_wcmp(const wchar_t *d, size_t dmax, const wchar_t *s,
                            size_t smax, size_t count) {
    size_t i;
    for (i = 0; i < dmax && i < smax && i < count; i++) {
        if (d[i] != s[i])
            return d[i] < s[i] ? -1 : 1;
        if (!d[i])
            return 0;
    }
    return 0;
}

/* the simple ASCII and Latin-1 case flip, as a case-insensitive equal */
static inline wchar_t fuzz_wflip(wchar_t c) {
    if ((c >= L'A' && c <= L'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7))
        return c + 0x20;
    if ((c >= L'a' && c <= L'z') || (c >= 0xe0 && c <= 0xfe && c != 0xf7))
        return c - 0x20;
    return c;
}

/* any code point beyond Unicode in the first n elements, also negative */
static inline int fuzz_wbeyond(const wchar_t *s, size_t n) {
    size_t i;
    for (i = 0; i < n && s[i]; i++)
        if ((uint32_t)s[i] > 0x10ffff)
            return 1;
    return 0;
}
#endif

#endif /* FUZZ_EXTWCHAR_H */
