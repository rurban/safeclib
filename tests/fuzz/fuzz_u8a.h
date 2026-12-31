/* Shared helpers for the u8 string fuzz harnesses (u8cat_s ... u8ncpy_s):
 * UTF-8 test strings with valid, case-folding, combining, and invalid
 * sequences, and an RFC 3629 validator independent of the library's.
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef FUZZ_U8A_H
#define FUZZ_U8A_H

#include "fuzz.h"
#include <ctype.h>
#ifdef SAFECLIB_ENABLE_U8
#include "safe_u8_lib.h"

typedef struct {
    const char *s;
    unsigned char len;
} u8a_token;

#define U8A_TOK(lit) {lit, sizeof(lit) - 1}
/* the valid tokens first, then the invalid ones */
static const u8a_token u8a_tokens[] = {
    {"\0", 1},
    U8A_TOK("a"),
    U8A_TOK("A"),
    U8A_TOK("s"),
    U8A_TOK("S"),
    U8A_TOK("k"),
    U8A_TOK("K"),
    U8A_TOK("0"),
    U8A_TOK("1"),
    U8A_TOK("9"),
    U8A_TOK(" "),
    U8A_TOK("\t"),
    U8A_TOK(","),
    U8A_TOK("-"),
    U8A_TOK("\x7f"),
    U8A_TOK("\xc3\xa4"),                 /* U+00E4 a with diaeresis */
    U8A_TOK("\xc3\x84"),                 /* U+00C4 A with diaeresis */
    U8A_TOK("\xc3\x9f"),                 /* U+00DF sharp s, folds to ss */
    U8A_TOK("\xe1\xba\x9e"),             /* U+1E9E capital sharp s */
    U8A_TOK("\xc4\xb0"),                 /* U+0130 I with dot above */
    U8A_TOK("\xc4\xb1"),                 /* U+0131 dotless i */
    U8A_TOK("\xe2\x84\xaa"),             /* U+212A Kelvin sign */
    U8A_TOK("\xe2\x84\xab"),             /* U+212B Angstrom sign, NFC C5 */
    U8A_TOK("\xc3\x85"),                 /* U+00C5 A with ring */
    U8A_TOK("A\xcc\x8a"),                /* A + U+030A, NFC C5 */
    U8A_TOK("e\xcc\x81"),                /* e + U+0301, NFC E9 */
    U8A_TOK("\xc3\xa9"),                 /* U+00E9 */
    U8A_TOK("\xcc\x81"),                 /* U+0301 combining acute */
    U8A_TOK("\xcd\x85"),                 /* U+0345 ypogegrammeni */
    U8A_TOK("\xce\xa3"),                 /* U+03A3 capital sigma */
    U8A_TOK("\xcf\x82"),                 /* U+03C2 final sigma */
    U8A_TOK("\xcf\x83"),                 /* U+03C3 small sigma */
    U8A_TOK("\xce\x90"),                 /* U+0390, NFD 3 codepoints */
    U8A_TOK("\xef\xac\x83"),             /* U+FB03 ffi ligature */
    U8A_TOK("\xc5\xbf"),                 /* U+017F long s */
    U8A_TOK("\xe2\x82\xac"),             /* U+20AC euro */
    U8A_TOK("\xea\xb0\x80"),             /* U+AC00 hangul syllable */
    U8A_TOK("\xe1\x84\x80\xe1\x85\xa1"), /* hangul L + V jamo, NFC AC00 */
    U8A_TOK("\xef\xbf\xbd"),             /* U+FFFD */
    U8A_TOK("\xf0\x9f\x98\x80"),         /* U+1F600 */
    U8A_TOK("\xf0\x9d\x85\xa0"),         /* U+1D160, NFD 3 codepoints */
    U8A_TOK("\xf4\x8f\xbf\xbf"),         /* U+10FFFF */
    U8A_TOK("\xc8\xba"), /* U+023A, lowercase U+2C65 is longer */
    /* invalid */
    U8A_TOK("\x80"), /* stray continuation */
    U8A_TOK("\xbf"),
    U8A_TOK("\xc0\x80"),         /* overlong NUL */
    U8A_TOK("\xc1\xbf"),         /* overlong */
    U8A_TOK("\xe0\x80\xaf"),     /* overlong */
    U8A_TOK("\xf0\x80\x80\xaf"), /* overlong */
    U8A_TOK("\xed\xa0\x80"),     /* surrogate U+D800 */
    U8A_TOK("\xed\xbf\xbf"),     /* surrogate U+DFFF */
    U8A_TOK("\xf4\x90\x80\x80"), /* U+110000 */
    U8A_TOK("\xf5\x80\x80\x80"),
    U8A_TOK("\xf8\x88\x80\x80\x80"), /* 5-byte form */
    U8A_TOK("\xff"),
    U8A_TOK("\xc3"),         /* truncated */
    U8A_TOK("\xe2\x82"),     /* truncated */
    U8A_TOK("\xf0\x9f\x98"), /* truncated */
    U8A_TOK("\xc3\x41"),     /* bad continuation */
};
#define U8A_NTOKENS (sizeof(u8a_tokens) / sizeof(*u8a_tokens))
#define U8A_NVALID 43

/* malloc exactly n bytes of UTF-8 tokens (the last one possibly cut at n,
   a truncated sequence at the buffer end), invalid tokens and raw bytes
   only with invalid_ok. With terminate and n > 0 the last byte is NUL. */
static inline char8_t *fuzz_u8text(fuzz_in *in, size_t n, int terminate,
                                   int invalid_ok) {
    char8_t *p = (char8_t *)malloc(n);
    size_t i = 0;
    if (!p)
        abort();
    while (i < n) {
        uint8_t c = fuzz_u8(in);
        if (invalid_ok && c >= 0xf8) {
            p[i++] = (char8_t)fuzz_u8(in);
        } else {
            const u8a_token *t =
                &u8a_tokens[c % (invalid_ok ? U8A_NTOKENS : U8A_NVALID)];
            size_t k;
            for (k = 0; k < t->len && i < n; k++)
                p[i++] = (char8_t)t->s[k];
        }
    }
    if (terminate && n)
        p[n - 1] = '\0';
    return p;
}

/* declared sequence length of a lead byte (1-4), 0 for a continuation
   byte or 0xf8-0xff */
static inline int u8a_decl(uint8_t c) {
    return c < 0x80   ? 1
           : c < 0xc0 ? 0
           : c < 0xe0 ? 2
           : c < 0xf0 ? 3
           : c < 0xf8 ? 4
                      : 0;
}

/* length of the well-formed sequence at s with n bytes available (Unicode
   table 3-7), else 0 */
static inline int u8a_seqlen(const char8_t *s, size_t n) {
    uint8_t c, lo = 0x80, hi = 0xbf;
    int len, i;
    if (!n)
        return 0;
    c = s[0];
    if (c < 0x80)
        return 1;
    if (c >= 0xc2 && c <= 0xdf)
        len = 2;
    else if (c >= 0xe0 && c <= 0xef) {
        len = 3;
        if (c == 0xe0)
            lo = 0xa0;
        else if (c == 0xed)
            hi = 0x9f;
    } else if (c >= 0xf0 && c <= 0xf4) {
        len = 4;
        if (c == 0xf0)
            lo = 0x90;
        else if (c == 0xf4)
            hi = 0x8f;
    } else
        return 0;
    if (n < (size_t)len)
        return 0;
    for (i = 1; i < len; i++) {
        uint8_t ci = s[i];
        if (ci < lo || ci > hi)
            return 0;
        lo = 0x80;
        hi = 0xbf;
    }
    return len;
}

/* decodes a well-formed sequence of len bytes */
static inline uint32_t u8a_decode(const char8_t *s, int len) {
    static const uint8_t mask[5] = {0, 0x7f, 0x1f, 0x0f, 0x07};
    uint32_t cp = s[0] & mask[len];
    int i;
    for (i = 1; i < len; i++)
        cp = (cp << 6) | (s[i] & 0x3f);
    return cp;
}

/* encodes a valid codepoint to buf, returns the length */
static inline int u8a_encode(uint32_t cp, char8_t *buf) {
    if (cp < 0x80) {
        buf[0] = (char8_t)cp;
        return 1;
    }
    if (cp < 0x800) {
        buf[0] = (char8_t)(0xc0 | (cp >> 6));
        buf[1] = (char8_t)(0x80 | (cp & 0x3f));
        return 2;
    }
    if (cp < 0x10000) {
        buf[0] = (char8_t)(0xe0 | (cp >> 12));
        buf[1] = (char8_t)(0x80 | ((cp >> 6) & 0x3f));
        buf[2] = (char8_t)(0x80 | (cp & 0x3f));
        return 3;
    }
    buf[0] = (char8_t)(0xf0 | (cp >> 18));
    buf[1] = (char8_t)(0x80 | ((cp >> 12) & 0x3f));
    buf[2] = (char8_t)(0x80 | ((cp >> 6) & 0x3f));
    buf[3] = (char8_t)(0x80 | (cp & 0x3f));
    return 4;
}

/* s up to the NUL or n bytes is well-formed UTF-8 */
static inline int u8a_valid(const char8_t *s, size_t n) {
    size_t i = 0;
    while (i < n && s[i]) {
        int len = u8a_seqlen(s + i, n - i);
        if (!len)
            return 0;
        i += (size_t)len;
    }
    return 1;
}

/* s up to the NUL or n bytes is ASCII */
static inline int u8a_ascii(const char8_t *s, size_t n) {
    size_t i;
    for (i = 0; i < n && s[i]; i++)
        if (s[i] >= 0x80)
            return 0;
    return 1;
}

/* malloc'ed NUL-terminated copy of s up to the NUL or n bytes */
static inline char8_t *u8a_cstr(const char8_t *s, size_t n) {
    size_t len = strnlen((const char *)s, n);
    char8_t *p = (char8_t *)malloc(len + 1);
    if (!p)
        abort();
    memcpy(p, s, len);
    p[len] = '\0';
    return p;
}

static inline int u8a_sign(int v) { return (v > 0) - (v < 0); }

/* iterates over the fully case-folded codepoints of s, not past rem bytes,
   folded by u8fc_s() of each single codepoint */
typedef struct {
    const char8_t *s;
    size_t rem;
    uint32_t folded[3];
    int len, pos;
} u8a_fc_iter;

/* 0 with the next folded codepoint, 1 at the end, -1 on invalid UTF-8 */
static inline int u8a_fc_next(u8a_fc_iter *it, uint32_t *cp) {
    while (it->pos == it->len) {
        char8_t one[5], out[16];
        rsize_t olen = 0;
        size_t i;
        int n;
        if (!it->rem || !*it->s)
            return 1;
        n = u8a_seqlen(it->s, it->rem);
        if (!n)
            return -1;
        memcpy(one, it->s, (size_t)n);
        one[n] = '\0';
        FUZZ_ASSERT(u8fc_s(out, sizeof(out), one, &olen) == EOK);
        it->s += n;
        it->rem -= (size_t)n;
        it->len = it->pos = 0;
        for (i = 0; i < olen;) {
            int k = u8a_seqlen(out + i, olen - i);
            FUZZ_ASSERT(k && it->len < 3);
            it->folded[it->len++] = u8a_decode(out + i, k);
            i += (size_t)k;
        }
    }
    *cp = it->folded[it->pos++];
    return 0;
}

/* model of u8fcu8_s: the first codepoint boundary p in dest (up to the
   NUL or dmax) where the folded src (up to the NUL or slen) is a prefix of
   the folded dest + p. Invalid UTF-8 is reported when the search reaches
   it. */
static inline errno_t u8a_fcu8_model(const char8_t *dest, size_t dmax,
                                     const char8_t *src, size_t slen,
                                     size_t *posp) {
    size_t p = 0;
    while (p < dmax && dest[p]) {
        u8a_fc_iter s = {src, slen, {0}, 0, 0};
        u8a_fc_iter d = {dest + p, dmax - p, {0}, 0, 0};
        int matched = 1, n;
        for (;;) {
            uint32_t scp, dcp;
            int r = u8a_fc_next(&s, &scp);
            if (r > 0)
                break;
            if (r < 0)
                return EILSEQ;
            r = u8a_fc_next(&d, &dcp);
            if (r < 0)
                return EILSEQ;
            if (r > 0 || dcp != scp) {
                matched = 0;
                break;
            }
        }
        if (matched) {
            *posp = p;
            return EOK;
        }
        n = u8a_seqlen(dest + p, dmax - p);
        if (!n)
            return EILSEQ;
        p += (size_t)n;
    }
    return ESNOTFND;
}

typedef errno_t (*u8a_fcu8_fn)(char8_t *dest, rsize_t dmax, const char8_t *src,
                               rsize_t slen, char8_t **substring);

/* the harness of u8fcu8_s and u8ifcu8_s */
static inline void u8a_fcu8_run(const uint8_t *data, size_t size,
                                u8a_fcu8_fn fn) {
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, 16);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    rsize_t slen = fuzz_dmax(&in, ssz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    int invalid_ok = fuzz_bool(&in);
    /* both are read up to the NUL or dmax/slen bytes: unterminated is
       fine */
    char8_t *dest = fuzz_u8text(&in, dsz, fuzz_bool(&in), invalid_ok);
    char8_t *src = fuzz_u8text(&in, ssz, fuzz_bool(&in), invalid_ok);
    char8_t *dorig, *sorig;
    char8_t *sub = (char8_t *)"";
    errno_t rc;

    fuzz_init();
    /* src inside dest mostly, ASCII case-swapped maybe */
    if (fuzz_bool(&in) && ssz && dsz) {
        size_t off = fuzz_index(&in, dsz);
        size_t n = fuzz_index(&in, dsz - off < ssz ? dsz - off : ssz) + 1;
        size_t i;
        int swap = fuzz_bool(&in);
        for (i = 0; i < n; i++) {
            char8_t c = src[i];
            if (swap && ((c | 0x20) >= 'a' && (c | 0x20) <= 'z'))
                c ^= 0x20;
            dest[off + i] = c;
        }
    }
    dorig = (char8_t *)fuzz_dup(dest, dsz);
    sorig = (char8_t *)fuzz_dup(src, ssz);
    {
        char8_t *dp = mode == 0 ? NULL : dest;
        const char8_t *sp = mode == 1 ? NULL : src;
        char8_t **subp = mode == 2 ? NULL : &sub;
        rc = fn(dp, dmax, sp, slen, subp);
    }

    FUZZ_ASSERT(!memcmp(dest, dorig, dsz));
    FUZZ_ASSERT(!memcmp(src, sorig, ssz));
    if (mode <= 2) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(mode == 2 || sub == NULL);
    } else if (dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (dmax ? ESLEMAX : ESZEROL));
        FUZZ_ASSERT(sub == NULL);
    } else if (slen == 0 || slen > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (slen ? ESLEMAX : ESZEROL));
        FUZZ_ASSERT(sub == NULL);
    } else {
        size_t pos = 0;
        errno_t expect = u8a_fcu8_model(dest, dmax, src, slen, &pos);
        FUZZ_ASSERT(rc == expect);
        FUZZ_ASSERT(rc == EOK ? sub == dest + pos : sub == NULL);
        if (rc == EOK && u8a_ascii(dest, dmax) && u8a_ascii(src, slen)) {
            /* the ASCII model: case-insensitive bytes */
            size_t i, slen2 = strnlen((const char *)src, slen);
            FUZZ_ASSERT(pos + slen2 <= dmax);
            for (i = 0; i < slen2; i++)
                FUZZ_ASSERT(tolower(dest[pos + i]) == tolower(src[i]));
        }
    }

    free(sorig);
    free(dorig);
    free(src);
    free(dest);
}

#endif /* SAFECLIB_ENABLE_U8 */
#endif /* FUZZ_U8A_H */
