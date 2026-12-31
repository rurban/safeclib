/* Shared helpers for the u8 fuzz harnesses u8norm_s ... wctou8_s: UTF-8
 * test strings made from interesting code points (case mappings, combining
 * classes, Hangul, astral, surrogates, beyond Unicode) or raw bytes, and an
 * RFC 3629 decoder/encoder independent of the library's.
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef FUZZ_U8B_H
#define FUZZ_U8B_H

#include "fuzz.h"
#ifdef SAFECLIB_ENABLE_U8
#include "safe_u8_lib.h"
#include <errno.h>
#include <limits.h>
#include <locale.h>

/* Decodes the well-formed UTF-8 sequence at s, of which n bytes are
   available, into *cpp. Returns its length 1-4, or 0 for a stray
   continuation byte, an invalid lead byte, a truncated sequence, an overlong
   encoding, a surrogate half or a code point beyond U+10FFFF. */
static inline int u8b_dec(const char8_t *s, size_t n, uint32_t *cpp) {
    const uint8_t c = (uint8_t)s[0];
    uint32_t cp;
    int len, i;

    if (!n)
        return 0;
    if (c < 0x80) {
        *cpp = c;
        return 1;
    }
    if (c >= 0xc2 && c <= 0xdf) {
        len = 2;
        cp = c & 0x1f;
    } else if (c >= 0xe0 && c <= 0xef) {
        len = 3;
        cp = c & 0x0f;
    } else if (c >= 0xf0 && c <= 0xf4) {
        len = 4;
        cp = c & 0x07;
    } else {
        return 0;
    }
    if (n < (size_t)len)
        return 0;
    for (i = 1; i < len; i++) {
        if (((uint8_t)s[i] & 0xc0) != 0x80)
            return 0;
        cp = (cp << 6) | ((uint8_t)s[i] & 0x3f);
    }
    if ((len == 3 && cp < 0x800) || (len == 4 && cp < 0x10000) ||
        (cp >= 0xd800 && cp <= 0xdfff) || cp > 0x10ffff)
        return 0;
    *cpp = cp;
    return len;
}

/* the UTF-8 length of cp, 0 for a surrogate half or beyond U+10FFFF */
static inline int u8b_cplen(uint32_t cp) {
    if (cp < 0x80)
        return 1;
    if (cp < 0x800)
        return 2;
    if (cp >= 0xd800 && cp <= 0xdfff)
        return 0;
    if (cp < 0x10000)
        return 3;
    if (cp <= 0x10ffff)
        return 4;
    return 0;
}

/* encodes cp to d (room for 4), returns u8b_cplen(cp) */
static inline int u8b_enc(char8_t *d, uint32_t cp) {
    const int len = u8b_cplen(cp);
    switch (len) {
    case 1:
        d[0] = (char8_t)cp;
        break;
    case 2:
        d[0] = (char8_t)(0xc0 | (cp >> 6));
        d[1] = (char8_t)(0x80 | (cp & 0x3f));
        break;
    case 3:
        d[0] = (char8_t)(0xe0 | (cp >> 12));
        d[1] = (char8_t)(0x80 | ((cp >> 6) & 0x3f));
        d[2] = (char8_t)(0x80 | (cp & 0x3f));
        break;
    case 4:
        d[0] = (char8_t)(0xf0 | (cp >> 18));
        d[1] = (char8_t)(0x80 | ((cp >> 12) & 0x3f));
        d[2] = (char8_t)(0x80 | ((cp >> 6) & 0x3f));
        d[3] = (char8_t)(0x80 | (cp & 0x3f));
        break;
    default:
        break;
    }
    return len;
}

/* Mostly a valid code point from a list with delimiters, CR/LF, case
   mappings changing the UTF-8 length, combining marks of several classes,
   decomposable and composable characters, Hangul syllables and jamos, and
   astral ones. Else any code point up to U+10FFFF. */
static inline uint32_t u8b_cp(fuzz_in *in) {
    static const uint32_t cps[] = {
        'a',     'A',     'b',     'e',     'z',     'Z',     '0',     ' ',
        '\t',    ',',     '.',     '\r',    '\n',    0x7f,    0xc4,    0xc5,
        0xdf,    0xe4,    0xe9,    0x130,   0x131,   0x17f,   0x1c5,   0x23f,
        0x250,   0x26b,   0x300,   0x301,   0x308,   0x30a,   0x313,   0x323,
        0x327,   0x345,   0x390,   0x3a3,   0x3b1,   0x3c2,   0x5b0,   0x93c,
        0x1100,  0x1161,  0x11a8,  0x1e9e,  0x1f82,  0x200d,  0x2126,  0x212b,
        0x2c65,  0x2c7e,  0x20ac,  0xac00,  0xac01,  0xd7a3,  0xfb03,  0xfffd,
        0x11099, 0x1109a, 0x110ba, 0x1d15e, 0x1f600, 0xe0001, 0x10ffff};
    const uint8_t c = fuzz_u8(in);
    if (c < 0xf0)
        return cps[c % (sizeof(cps) / sizeof(*cps))];
    return fuzz_u32(in) % 0x110000;
}

/* malloc exactly n bytes (n == 0 too): mostly valid UTF-8 from u8b_cp(),
   else fuzz_char() bytes, so with invalid or truncated sequences. With
   terminate and n > 0 the last byte is NUL. Else the buffer may be
   unterminated, and may also end with a truncated sequence. */
static inline char8_t *u8b_str(fuzz_in *in, size_t n, int terminate) {
    char8_t *p = (char8_t *)malloc(n);
    const int valid = fuzz_op(in, 4) != 0;
    size_t i = 0;
    if (!p)
        abort();
    while (i < n) {
        if (valid) {
            char8_t tmp[4];
            const int len = u8b_enc(tmp, u8b_cp(in));
            if (len && i + (size_t)len <= n) {
                memcpy(p + i, tmp, (size_t)len);
                i += (size_t)len;
            } else {
                p[i] = (char8_t)('a' + i % 26);
                i++;
            }
        } else {
            p[i++] = (char8_t)fuzz_char(in);
        }
    }
    if (terminate && n) {
        p[n - 1] = '\0';
        /* do not end a valid string with a truncated sequence */
        if (valid) {
            for (i = n - 1; i > 0 && (p[i - 1] & 0xc0) == 0x80; i--)
                ;
            if (i > 0 && p[i - 1] >= 0xc0) {
                uint32_t cp;
                if (!u8b_dec(p + i - 1, n - i, &cp))
                    memset(p + i - 1, 'x', n - i);
            }
        }
    }
    return p;
}

/* a NULL the compiler cannot see, for the arguments the headers reject as
   a literal NULL at compile-time */
static inline void *u8b_null(void) {
    static void *volatile p;
    return p;
}
#define U8B_NULL(type) ((type)u8b_null())

/* bytes [from, to) of p are 0 */
static inline int u8b_zero(const void *p, size_t from, size_t to) {
    const char *s = (const char *)p;
    for (; from < to; from++)
        if (s[from])
            return 0;
    return 1;
}

/* the libc multibyte conversions use UTF-8 */
static inline void u8b_locale(void) {
    static int done;
    if (!done) {
        if (!setlocale(LC_ALL, "C.UTF-8") && !setlocale(LC_ALL, "C.utf8")) {
            fprintf(stderr, "no C.UTF-8 locale\n");
            abort();
        }
        done = 1;
    }
}

#endif /* SAFECLIB_ENABLE_U8 */
#endif /* FUZZ_U8B_H */
