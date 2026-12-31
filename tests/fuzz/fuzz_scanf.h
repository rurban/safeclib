/* Shared format grammar, argument dispatch and libc oracle for the scanf_s
 * family fuzzers, see fuzz.h.
 *
 * A format is built from directives: literal chars, whitespace, %%, and
 * conversions %[*][width][hh|h|l|ll|j|z|t|L](d|i|u|x|X|o|p|f|e|g|a|c|s|[set])
 * including %lc %ls %l[, at most one terminal %n, an invalid conversion, an
 * invalid destination size (0 or > RSIZE_MAX_STR) or a NULL destination,
 * where the safe function must stop. Every non-suppressed conversion gets a
 * destination of exactly its size, %c %s %[ also their rsize_t size.
 *
 * The oracle is libc *scanf on the same input with a format lfmt, which has
 * a %n before and after each conversion to record the input positions, and
 * the width of the %c %s %[ conversions capped to their size + 1, so that
 * libc stores the chars which the safe function rejects as too many:
 * then it must fail with ESNOSPC (and EOF), with only the first size - 1
 * chars and a NUL written (size chars for %c). Otherwise the return value
 * and all stored values must equal libc's, and nothing written past each
 * destination size, nor into destinations after the failing conversion.
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef FUZZ_SCANF_H
#define FUZZ_SCANF_H

#include "fuzz.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <unistd.h>
#ifndef SAFECLIB_DISABLE_WCHAR
#include <wctype.h>
#endif

#define SCAN_MAXCONV 5 /* conversions per format, all may take arguments */
#define SCAN_MAXDIR 8  /* directives per format */
#define SCAN_MAXIN 48  /* input chars */
#define SCAN_REFN 64   /* elements of the libc %c %s %[ buffers */
#define SCAN_NLP 16    /* libc arguments: 3 per conversion */

enum { SK_INT, SK_PTR, SK_FLT, SK_CHR, SK_STR, SK_SET, SK_N, SK_BAD };
/* conversions where the safe function must stop when it reaches them */
enum { ST_NONE, ST_N, ST_BADSZ, ST_NULL, ST_FMT };

typedef struct {
    int kind, term, conv;
    int supp, width, mod, sgn, wide;
    int lwidth;    /* the width in the libc format, 0 for none */
    size_t esz, n; /* element size, allocated elements */
    rsize_t dsz;   /* the size argument of %c %s %[ */
    unsigned char *dest, *orig, *ref;
    int pre, post; /* libc input positions, -1 if not reached */
} scan_conv;

typedef struct {
    char fmt[384];
    char lfmt[512];
    size_t flen, llen;
    scan_conv cv[SCAN_MAXCONV];
    int ncv;
    int ntok;    /* arguments: pointer, or pointer and size */
    int code;    /* (1 << ntok) | bitmask of the tokens with a size */
    int cmp;     /* 0: outside the libc comparable grammar */
    int nolibc;  /* compare all but the values with libc */
    int wstream; /* a wide stream function */
    void *tp[SCAN_MAXCONV];
    rsize_t ts[SCAN_MAXCONV];
    void *lp[SCAN_NLP];
    int nlp;
    long long scratch;
} scan_fmt;

#define SCAN_P(f, k) (f)->tp[k]
#define SCAN_PS(f, k) (f)->tp[k], (f)->ts[k]
#define SCAN_LP(f)                                                             \
    (f)->lp[0], (f)->lp[1], (f)->lp[2], (f)->lp[3], (f)->lp[4], (f)->lp[5],    \
        (f)->lp[6], (f)->lp[7], (f)->lp[8], (f)->lp[9], (f)->lp[10],           \
        (f)->lp[11], (f)->lp[12], (f)->lp[13], (f)->lp[14], (f)->lp[15]

/* Calls CALL(...) with the arguments of f, each of the exact type the
   format expects: void * for pointers, rsize_t for sizes. */
#define SCAN_DISPATCH(f, rc, CALL)                                             \
    switch ((f)->code) {                                                       \
    case 1:                                                                    \
        rc = CALL();                                                           \
        break;                                                                 \
    case 2:                                                                    \
        rc = CALL(SCAN_P(f, 0));                                               \
        break;                                                                 \
    case 3:                                                                    \
        rc = CALL(SCAN_PS(f, 0));                                              \
        break;                                                                 \
    case 4:                                                                    \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1));                                 \
        break;                                                                 \
    case 5:                                                                    \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1));                                \
        break;                                                                 \
    case 6:                                                                    \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1));                                \
        break;                                                                 \
    case 7:                                                                    \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1));                               \
        break;                                                                 \
    case 8:                                                                    \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_P(f, 2));                   \
        break;                                                                 \
    case 9:                                                                    \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_P(f, 2));                  \
        break;                                                                 \
    case 10:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2));                  \
        break;                                                                 \
    case 11:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2));                 \
        break;                                                                 \
    case 12:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2));                  \
        break;                                                                 \
    case 13:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2));                 \
        break;                                                                 \
    case 14:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2));                 \
        break;                                                                 \
    case 15:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2));                \
        break;                                                                 \
    case 16:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_P(f, 3));     \
        break;                                                                 \
    case 17:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_P(f, 3));    \
        break;                                                                 \
    case 18:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_P(f, 3));    \
        break;                                                                 \
    case 19:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_P(f, 3));   \
        break;                                                                 \
    case 20:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3));    \
        break;                                                                 \
    case 21:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3));   \
        break;                                                                 \
    case 22:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3));   \
        break;                                                                 \
    case 23:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3));  \
        break;                                                                 \
    case 24:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3));    \
        break;                                                                 \
    case 25:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3));   \
        break;                                                                 \
    case 26:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3));   \
        break;                                                                 \
    case 27:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3));  \
        break;                                                                 \
    case 28:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3));   \
        break;                                                                 \
    case 29:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3));  \
        break;                                                                 \
    case 30:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3));  \
        break;                                                                 \
    case 31:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3)); \
        break;                                                                 \
    case 32:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_P(f, 3),      \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 33:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_P(f, 3),     \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 34:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_P(f, 3),     \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 35:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_P(f, 3),    \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 36:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3),     \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 37:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3),    \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 38:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3),    \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 39:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3),   \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 40:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3),     \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 41:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3),    \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 42:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3),    \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 43:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3),   \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 44:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3),    \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 45:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3),   \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 46:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3),   \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 47:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3),  \
                  SCAN_P(f, 4));                                               \
        break;                                                                 \
    case 48:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_P(f, 3),      \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 49:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_P(f, 3),     \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 50:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_P(f, 3),     \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 51:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_P(f, 3),    \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 52:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3),     \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 53:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3),    \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 54:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3),    \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 55:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_P(f, 3),   \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 56:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3),     \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 57:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3),    \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 58:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3),    \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 59:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_P(f, 2), SCAN_PS(f, 3),   \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 60:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3),    \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 61:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_P(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3),   \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 62:                                                                   \
        rc = CALL(SCAN_P(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3),   \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    case 63:                                                                   \
        rc = CALL(SCAN_PS(f, 0), SCAN_PS(f, 1), SCAN_PS(f, 2), SCAN_PS(f, 3),  \
                  SCAN_PS(f, 4));                                              \
        break;                                                                 \
    default:                                                                   \
        abort();                                                               \
    }

static const char *const scan_int_mod[] = {"",   "hh", "h", "l",
                                           "ll", "j",  "z", "t"};
static const size_t scan_int_size[] = {
    sizeof(int),       sizeof(char),     sizeof(short),  sizeof(long),
    sizeof(long long), sizeof(intmax_t), sizeof(size_t), sizeof(ptrdiff_t)};
static const char *const scan_flt_mod[] = {"", "l", "L"};
static const size_t scan_flt_size[] = {sizeof(float), sizeof(double),
                                       sizeof(long double)};

static void scan_cat(char *buf, size_t *len, size_t cap, const char *s) {
    size_t n = strlen(s);
    if (*len + n >= cap)
        abort(); /* the buffers are large enough for SCAN_MAXDIR */
    memcpy(buf + *len, s, n + 1);
    *len += n;
}

static void scan_catc(char *buf, size_t *len, size_t cap, char c) {
    char s[2];
    s[0] = c;
    s[1] = '\0';
    scan_cat(buf, len, cap, s);
}

static void scan_fcat(scan_fmt *f, const char *s) {
    scan_cat(f->fmt, &f->flen, sizeof(f->fmt), s);
}
static void scan_lcat(scan_fmt *f, const char *s) {
    scan_cat(f->lfmt, &f->llen, sizeof(f->lfmt), s);
}
static void scan_both(scan_fmt *f, const char *s) {
    scan_fcat(f, s);
    scan_lcat(f, s);
}

static void scan_lp(scan_fmt *f, void *p) {
    if (f->nlp >= SCAN_NLP)
        abort();
    f->lp[f->nlp++] = p;
}

static void scan_tok(scan_fmt *f, void *p, int sized, rsize_t sz) {
    f->tp[f->ntok] = p;
    f->ts[f->ntok] = sz;
    if (sized)
        f->code |= 1 << f->ntok;
    f->ntok++;
}

/* the set of a %[ conversion, with ']' or '-' first, ranges, and '^' */
static void scan_set(fuzz_in *in, char *set, size_t cap) {
    static const char alpha[] = "abcxz09-^ \t.\xc3";
    static const char *const ranges[] = {"a-f", "0-9", "x-a", "--z", "a-"};
    size_t len = 0;
    int i, n = (int)fuzz_op(in, 5);
    set[0] = '\0';
    if (fuzz_op(in, 3) == 0)
        scan_catc(set, &len, cap, '^');
    switch (fuzz_op(in, 6)) {
    case 0:
        scan_catc(set, &len, cap, ']');
        break;
    case 1:
        scan_catc(set, &len, cap, '-');
        break;
    default:
        if (!n)
            n = 1;
    }
    for (i = 0; i < n; i++) {
        if (fuzz_op(in, 4) == 0)
            scan_cat(set, &len, cap, ranges[fuzz_index(in, 5)]);
        else {
            char ch = alpha[fuzz_index(in, sizeof(alpha) - 1)];
            scan_catc(set, &len, cap, !len && ch == '^' ? 'a' : ch);
        }
    }
}

/* libc and the safe functions agree on a '-' first, last, or in a range
   a-b with a < b between two other chars; other uses of '-' in a %[ set
   are implementation-defined */
static int scan_set_plain(const char *set) {
    const unsigned char *s = (const unsigned char *)set;
    size_t i, n;
    if (*s == '^')
        s++;
    if (*s == ']' || *s == '-')
        s++;
    n = strlen((const char *)s);
    for (i = 0; i + 1 < n; i++) {
        if (s[i] != '-')
            continue;
        if (i == 0 || s[i - 1] == '-' || s[i + 1] == '-' ||
            s[i - 1] >= s[i + 1] || (i >= 2 && s[i - 2] == '-'))
            return 0;
    }
    return 1;
}

/* one conversion; returns 0 if no more directives may follow */
static int scan_gen_conv(fuzz_in *in, scan_fmt *f) {
    scan_conv *c = &f->cv[f->ncv++];
    char conv, set[32], num[24];
    const char *mod = "";
    unsigned t = fuzz_op(in, 18);
    unsigned w = fuzz_u8(in);

    c->pre = c->post = -1;
    c->supp = fuzz_op(in, 6) == 0;
    c->width = w < 140 ? 0 : w < 252 ? 1 + (int)(w % 20) : -1;
    set[0] = '\0';
    if (t < 6) {
        unsigned m = fuzz_op(in, 8);
        c->kind = SK_INT;
        conv = "diuxXo"[t];
        c->sgn = t < 2;
        c->mod = (int)m;
        mod = scan_int_mod[m];
        c->esz = scan_int_size[m];
    } else if (t == 6) {
        c->kind = SK_PTR;
        conv = 'p';
        c->esz = sizeof(void *);
    } else if (t < 9) {
        unsigned m = fuzz_op(in, 3);
        c->kind = SK_FLT;
        conv = "fegaEGFA"[fuzz_op(in, 8)];
        c->mod = (int)m;
        mod = scan_flt_mod[m];
        c->esz = scan_flt_size[m];
    } else if (t < 15) {
        unsigned k = (t - 9) % 3;
        c->kind = SK_CHR + (int)k;
        conv = "cs["[k];
        c->wide = t >= 12 && fuzz_op(in, 3) == 0;
        if (c->wide)
            mod = "l";
#ifndef SAFECLIB_DISABLE_WCHAR
        c->esz = c->wide ? sizeof(wchar_t) : 1;
#else
        c->esz = 1;
        c->wide = 0;
        mod = "";
#endif
        if (conv == '[') {
            scan_set(in, set, sizeof(set));
            if (!scan_set_plain(set))
                f->cmp = 0;
        }
    } else if (t < 17) {
        /* %n, illegal: must be rejected when reached */
        static const char *const nmod[] = {"", "hh", "h", "l", "ll"};
        c->kind = SK_N;
        c->term = ST_N;
        conv = 'n';
        mod = nmod[fuzz_op(in, 5)];
    } else {
        /* an invalid conversion, or an unterminated %[ */
        static const char bad[] = "ykKwbB!#&@";
        c->kind = SK_BAD;
        c->term = ST_FMT;
        c->supp = 0;
        if (fuzz_bool(in)) {
            c->supp = 1;
            conv = '[';
            scan_set(in, set, sizeof(set));
            set[0] = set[0] == ']' ? 'a' : set[0];
        } else {
            conv = fuzz_bool(in) ? '\0' : bad[fuzz_index(in, sizeof(bad) - 1)];
        }
    }

    if (c->kind <= SK_SET && !c->supp) {
        c->n = (c->kind >= SK_CHR) ? 1 + fuzz_index(in, 16) : 1;
        c->dsz = c->n;
        if (fuzz_op(in, 24) == 0) {
            c->term = ST_NULL;
        } else if (c->kind >= SK_CHR) {
            switch (fuzz_op(in, 16)) {
            case 0:
                c->dsz = 0;
                c->term = ST_BADSZ;
                break;
            case 1:
                c->dsz = RSIZE_MAX_STR + 1;
                c->term = ST_BADSZ;
                break;
            case 2:
            case 3:
            case 4:
                c->dsz = 1 + fuzz_index(in, c->n);
                break;
            default:
                break;
            }
        }
        if (c->term != ST_NULL) {
            c->dest = (unsigned char *)fuzz_mem(in, c->n * c->esz);
            c->orig = (unsigned char *)fuzz_dup(c->dest, c->n * c->esz);
            c->ref = (unsigned char *)calloc(c->kind >= SK_CHR ? SCAN_REFN : 1,
                                             c->esz);
            if (!c->ref)
                abort();
        }
    }

    /* the libc width: capped so that libc stores one char more than the
       safe function may */
    c->lwidth = c->width > 0 ? c->width : 0;
    if (c->kind >= SK_CHR && c->kind <= SK_SET && !c->supp && !c->term) {
        if (c->kind == SK_CHR) {
            int wd = c->width > 0 ? c->width : 1;
            if ((rsize_t)wd > c->dsz)
                c->lwidth = (int)c->dsz + 1;
        } else if (c->width <= 0 || (rsize_t)c->width > c->dsz) {
            c->lwidth = (int)c->dsz;
        }
    }
    if (c->width < 0)
        f->cmp = 0;
    c->conv = conv;

    scan_lcat(f, "%n");
    scan_lp(f, &c->pre);
    scan_fcat(f, "%");
    if (c->supp)
        scan_fcat(f, "*");
    if (c->width > 0) {
        snprintf(num, sizeof(num), "%d", c->width);
        scan_fcat(f, num);
    } else if (c->width < 0) {
        scan_fcat(f, "99999999999");
    }
    scan_fcat(f, mod);
    scan_catc(f->fmt, &f->flen, sizeof(f->fmt), conv);
    if (conv == '[') {
        scan_fcat(f, set);
        if (c->kind != SK_BAD)
            scan_fcat(f, "]");
    }

    /* the arguments of the safe function */
    if (!c->supp) {
        if (c->kind == SK_N || c->kind == SK_BAD)
            scan_tok(f, &f->scratch, 0, 0);
        else if (c->kind >= SK_CHR)
            scan_tok(f, c->dest, 1, c->dsz);
        else
            scan_tok(f, c->dest, 0, 0);
    }
    if (c->term)
        return 0;

    /* the libc conversion between the two %n */
    scan_lcat(f, "%");
    if (c->supp)
        scan_lcat(f, "*");
    if (c->lwidth) {
        snprintf(num, sizeof(num), "%d", c->lwidth);
        scan_lcat(f, num);
    }
    scan_lcat(f, mod);
    scan_catc(f->lfmt, &f->llen, sizeof(f->lfmt), conv);
    if (conv == '[') {
        scan_lcat(f, set);
        scan_lcat(f, "]");
    }
    if (!c->supp)
        scan_lp(f, c->ref);
    scan_lcat(f, "%n");
    scan_lp(f, &c->post);
    return 1;
}

/* builds f->fmt and f->lfmt with the destinations */
static void scan_gen(fuzz_in *in, scan_fmt *f) {
    static const char lit[] = "abx09-+.,:]^z\xc3";
    static const char *const ws[] = {" ", "\t", "\n", "  "};
    int d, ndir = 1 + (int)fuzz_op(in, SCAN_MAXDIR);

    memset(f, 0, sizeof(*f));
    f->cmp = 1;
    for (d = 0; d < ndir; d++) {
        unsigned op = fuzz_op(in, 8);
        if (op >= 3 && f->ncv < SCAN_MAXCONV) {
            if (!scan_gen_conv(in, f))
                break;
        } else if (op == 0) {
            scan_both(f, ws[fuzz_index(in, 4)]);
        } else if (op == 1) {
            scan_both(f, "%%");
        } else {
            char s[2];
            s[0] = lit[fuzz_index(in, sizeof(lit) - 1)];
            s[1] = '\0';
            scan_both(f, s);
        }
    }
    f->code |= 1 << f->ntok;
}

static void scan_free(scan_fmt *f) {
    int k;
    for (k = 0; k < f->ncv; k++) {
        free(f->cv[k].dest);
        free(f->cv[k].orig);
        free(f->cv[k].ref);
    }
}

/* the safe functions reject a "%n" not preceded by '%' upfront */
static int scan_n_precheck(const char *fmt) {
    const char *p = strstr(fmt, "%n");
    return p && (p == fmt || p[-1] != '%');
}

/* the input chars, from a small alphabet for likely matches, plus wide
   chars for the wide functions */
static size_t scan_input(fuzz_in *in, unsigned *u, int wide) {
    static const char alpha[] = "0123456789  \t\n-+xXabcdefABF.eEpPnNiIl]^,:z"
                                "\xc3\xa4\x80\xff";
    static const unsigned walpha[] = {0xe4,    0x85,      0xa0,     0x2000,
                                      0x3000,  0xff10,    0x10ffff, 0x110000,
                                      0x1f600, 0x7fffffff};
    size_t i, n = fuzz_size(in, SCAN_MAXIN);
    for (i = 0; i < n; i++) {
        uint8_t b = fuzz_u8(in);
        if (b < 0xe8)
            u[i] = (unsigned char)alpha[b % (sizeof(alpha) - 1)];
        else if (wide && b < 0xf8)
            u[i] = walpha[b % (sizeof(walpha) / sizeof(*walpha))];
        else
            u[i] = fuzz_u8(in);
    }
    return n;
}

static int scan_isspace(unsigned c, int wide) {
#ifndef SAFECLIB_DISABLE_WCHAR
    if (wide)
        return iswspace((wint_t)c);
#endif
    return c < 256 && isspace((int)c);
}

/* where the conversion starts reading, after skipping whitespace */
static int scan_start(const scan_conv *c, const unsigned *u, size_t nu,
                      int wide) {
    int p = c->pre;
    if (c->kind == SK_CHR || c->kind == SK_SET)
        return p;
    while ((size_t)p < nu && scan_isspace(u[p], wide))
        p++;
    return p;
}

/* signed libc conversions clamp to LONG_MIN/MAX first, then truncate, the
   safe ones truncate the 64 bit value: compare only within long long */
static int scan_int_cmp(const scan_conv *c, const unsigned *u, size_t nu,
                        int wide) {
    char buf[SCAN_MAXIN + 1];
    int s = scan_start(c, u, nu, wide), i, n = c->post - s;
    if (c->sgn) {
        for (i = 0; i < n; i++)
            buf[i] = (char)u[s + i];
        buf[n] = '\0';
        errno = 0;
        (void)strtoll(buf, NULL, c->conv == 'i' ? 0 : 10);
        if (errno == ERANGE)
            return 1;
    }
    return !memcmp(c->dest, c->ref, c->esz);
}

static int scan_flt_cmp(const scan_conv *c) {
    switch (c->mod) {
    case 0: {
        float a, b;
        memcpy(&a, c->dest, sizeof(a));
        memcpy(&b, c->ref, sizeof(b));
        return (isnan(a) && isnan(b)) || !memcmp(&a, &b, sizeof(a));
    }
    case 1: {
        double a, b;
        memcpy(&a, c->dest, sizeof(a));
        memcpy(&b, c->ref, sizeof(b));
        return (isnan(a) && isnan(b)) || !memcmp(&a, &b, sizeof(a));
    }
    default: {
        long double a, b;
        memcpy(&a, c->dest, sizeof(a));
        memcpy(&b, c->ref, sizeof(b));
        return (isnan(a) && isnan(b)) || (a == b && signbit(a) == signbit(b));
    }
    }
}

/* the stored value equals libc's */
static void scan_cmp(const scan_conv *c, const unsigned *u, size_t nu,
                     int wide) {
    switch (c->kind) {
    case SK_INT:
        FUZZ_ASSERT(scan_int_cmp(c, u, nu, wide));
        break;
    case SK_PTR:
        FUZZ_ASSERT(!memcmp(c->dest, c->ref, c->esz));
        break;
    case SK_FLT:
        FUZZ_ASSERT(scan_flt_cmp(c));
        break;
    case SK_CHR:
        FUZZ_ASSERT(!memcmp(c->dest, c->ref,
                            (size_t)(c->width > 0 ? c->width : 1) * c->esz));
        break;
    default: { /* %s %[: the chars and the NUL */
        int cnt = c->post - scan_start(c, u, nu, wide);
        FUZZ_ASSERT(!memcmp(c->dest, c->ref, (size_t)(cnt + 1) * c->esz));
        break;
    }
    }
}

/* a char above 0x7f in u[from, to) */
static int scan_high(const unsigned *u, int from, size_t to) {
    size_t i;
    for (i = (size_t)from; i < to; i++)
        if (u[i] > 0x7f)
            return 1;
    return 0;
}

/* the wide %s of the safe functions ends at these Unicode spaces, also in
   the C locale, where iswspace() is false for them */
static int scan_uspace(const unsigned *u, int from, size_t to) {
    size_t i;
    for (i = (size_t)from; i < to; i++)
        if (u[i] == 0x85 || (u[i] >= 0x2000 && u[i] <= 0x200a) ||
            u[i] == 0x2028 || u[i] == 0x2029 || u[i] == 0x205f ||
            u[i] == 0x3000)
            return 1;
    return 0;
}

static int scan_nul(const unsigned *u, int from, size_t to) {
    size_t i;
    for (i = (size_t)from; i < to; i++)
        if (!u[i])
            return 1;
    return 0;
}

/* u[from, nu) starts with the ASCII prefix s, case-insensitive */
static int scan_at(const unsigned *u, int from, size_t nu, const char *s) {
    size_t i = (size_t)from;
    for (; *s; s++, i++)
        if (i >= nu || (u[i] | 0x20) != (unsigned)(*s | 0x20))
            return 0;
    return 1;
}

/* SCAN_DEBUG=1 prints the formats, input and results */
static void scan_debug(const scan_fmt *f, const unsigned *u, size_t nu, int rc,
                       int err, int rcl) {
    size_t i;
    int k;
    if (!getenv("SCAN_DEBUG"))
        return;
    fprintf(stderr, "fmt \"%s\"\nlfmt \"%s\"\ninput[%zu]:", f->fmt, f->lfmt,
            nu);
    for (i = 0; i < nu; i++)
        fprintf(stderr, " %x", u[i]);
    fprintf(stderr, "\nrc %d errno %d, libc %d\n", rc, err, rcl);
    for (k = 0; k < f->ncv; k++)
        fprintf(stderr, "  conv %d: kind %d term %d dsz %zu pre %d post %d\n",
                k, f->cv[k].kind, f->cv[k].term, (size_t)f->cv[k].dsz,
                f->cv[k].pre, f->cv[k].post);
}

/* Checks the result rc, errno err of the safe function against libc's
   result rcl and positions on the input u[0, nu). Returns 1 if both ended
   normally (no runtime-constraint violation), so the rest of a stream
   must be the same. */
static int scan_check(scan_fmt *f, int rc, int err, int rcl, const unsigned *u,
                      size_t nu, int wide) {
    int k, j, assigned = 0, stop = -1, normal = 0;
    const scan_conv *c;

    /* nothing written past the size argument */
    for (k = 0; k < f->ncv; k++) {
        c = &f->cv[k];
        if (c->dest && c->dsz <= c->n)
            FUZZ_ASSERT_UNCHANGED(c->orig, c->dest, c->dsz * c->esz,
                                  c->n * c->esz);
    }
    if (scan_n_precheck(f->fmt)) {
        FUZZ_ASSERT(rc == EOF);
        FUZZ_ASSERT(err == EINVAL);
    } else if (!f->cmp) {
        FUZZ_ASSERT(rc >= EOF && rc <= f->ntok);
        return 0;
    } else {
        for (k = 0; k < f->ncv; k++) {
            c = &f->cv[k];
            if (c->pre < 0) {
                k--; /* not reached: untouched */
                break;
            }
            /* %lc %ls %l[ of a narrow input, or %c %s %[ of a wide input,
               convert the chars with mbrtowc() or wctomb(): the C locale
               has no chars above 0x7f, so the safe function stops with an
               encoding error (EILSEQ input failure), libc with a matching
               failure, or glibc's %l[ even converts them */
            if (c->kind >= SK_CHR && c->kind <= SK_SET && c->wide != wide &&
                err == EILSEQ && rc == (assigned ? assigned : EOF) &&
                scan_high(u, c->pre, c->post < 0 ? nu : (size_t)c->post))
                goto done;
            if (c->kind == SK_PTR && !c->term &&
                scan_at(u, scan_start(c, u, nu, wide), nu, "(")) {
                /* glibc's %p also reads its printf "(nil)", the safe
                   functions only hex numbers: the %p input format is
                   implementation-defined (C11 7.21.6.2p12) */
                FUZZ_ASSERT(rc >= EOF && rc <= f->ntok);
                return 0;
            }
            if (f->wstream && c->conv == 'i' && !c->term &&
                (scan_at(u, scan_start(c, u, nu, wide), nu, "0b") ||
                 scan_at(u, scan_start(c, u, nu, wide), nu, "+0b") ||
                 scan_at(u, scan_start(c, u, nu, wide), nu, "-0b"))) {
                /* the wide stream functions convert numbers with the
                   platform fwscanf(), which the library links as glibc's
                   C23 __isoc23_fwscanf: its %i reads a 0b binary prefix,
                   the C99 one of this oracle does not */
                FUZZ_ASSERT(rc >= EOF && rc <= f->ntok);
                return 0;
            }
            if ((wide && c->kind == SK_STR && !c->term &&
                 scan_uspace(u, scan_start(c, u, nu, wide), nu)) ||
                (!wide && c->wide && !c->term && scan_nul(u, c->pre, nu))) {
                /* also a NUL byte of a stream, which mbrtowc() converts
                   to L'\0' for the safe %ls, but glibc fails on */
                FUZZ_ASSERT(rc >= EOF && rc <= f->ntok);
                return 0;
            }
            switch (c->term) {
            case ST_N:
                FUZZ_ASSERT(rc == EOF);
                FUZZ_ASSERT(err == EINVAL);
                break;
            case ST_BADSZ:
                FUZZ_ASSERT(rc == EOF);
                FUZZ_ASSERT(err == ESZEROL);
                break;
            case ST_NULL:
                FUZZ_ASSERT(rc == EOF);
                FUZZ_ASSERT(err == ESNULLP);
                break;
            case ST_FMT:
                FUZZ_ASSERT(rc == (assigned ? assigned : EOF));
                break;
            default:
                break;
            }
            if (c->term)
                goto done;
            if (!c->supp && c->kind >= SK_CHR && c->post >= 0) {
                int cnt = c->post - scan_start(c, u, nu, wide);
                rsize_t cap = c->kind == SK_CHR ? c->dsz : c->dsz - 1;
                if ((rsize_t)cnt > cap) {
                    /* too small: ESNOSPC, only the chars that fit */
                    FUZZ_ASSERT(rc == EOF);
                    FUZZ_ASSERT(err == ESNOSPC);
                    FUZZ_ASSERT(!memcmp(c->dest, c->ref, cap * c->esz));
                    if (c->kind != SK_CHR) {
                        for (j = 0; j < (int)c->esz; j++)
                            FUZZ_ASSERT(c->dest[cap * c->esz + j] == 0);
                    }
                    goto done;
                }
            }
            if (c->kind == SK_FLT && c->post < 0 &&
                (size_t)scan_start(c, u, nu, wide) < nu) {
                /* libc fails on a float input item which is only a
                   prefix of a matching sequence, like "1e+" or "0x", as
                   C11 7.21.6.2p9 says, the safe functions push back to
                   the longest matching sequence, like musl: unknown */
                FUZZ_ASSERT(rc >= EOF && rc <= f->ntok);
                return 0;
            }
            if (c->post < 0)
                break;
            if (!c->supp) {
                assigned++;
                if (!f->nolibc)
                    scan_cmp(c, u, nu, wide);
            }
        }
        FUZZ_ASSERT(rc == rcl);
        normal = 1;
    done:
        stop = k;
    }
    /* the destinations after the stop are untouched */
    for (j = stop + 1; j < f->ncv; j++) {
        c = &f->cv[j];
        if (c->dest && c->dsz <= c->n)
            FUZZ_ASSERT(!memcmp(c->orig, c->dest, c->n * c->esz));
    }
    return normal;
}

/* no destination touched, e.g. after a NULL buffer or format */
static void scan_unchanged(const scan_fmt *f) {
    int k;
    for (k = 0; k < f->ncv; k++) {
        const scan_conv *c = &f->cv[k];
        if (c->dest)
            FUZZ_ASSERT(!memcmp(c->orig, c->dest, c->n * c->esz));
    }
}

/* strict UTF-8: no overlong forms, surrogates, or > U+10FFFF */
static int scan_u8_valid(const unsigned char *s) {
    while (*s) {
        unsigned c = *s, cp, min, n, i;
        if (c < 0x80) {
            s++;
            continue;
        } else if ((c & 0xe0) == 0xc0) {
            n = 1, cp = c & 0x1f, min = 0x80;
        } else if ((c & 0xf0) == 0xe0) {
            n = 2, cp = c & 0x0f, min = 0x800;
        } else if ((c & 0xf8) == 0xf0) {
            n = 3, cp = c & 0x07, min = 0x10000;
        } else {
            return 0;
        }
        for (i = 1; i <= n; i++) {
            if ((s[i] & 0xc0) != 0x80)
                return 0;
            cp = cp << 6 | (s[i] & 0x3f);
        }
        if (cp < min || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff))
            return 0;
        s += n + 1;
    }
    return 1;
}

typedef int (*scan_str_fn)(scan_fmt *f, const char *src, const char *fmt);

/* sscanf_s-like: scans the NUL-terminated string src. With u8, invalid
   UTF-8 must be rejected with EILSEQ. */
static int scan_fuzz_str(const uint8_t *data, size_t size, scan_str_fn call,
                         int u8) {
    fuzz_in in = {data, size};
    scan_fmt f;
    unsigned u[SCAN_MAXIN];
    unsigned nullop = fuzz_op(&in, 32);
    size_t i, nu = scan_input(&in, u, 0);
    char *src = (char *)malloc(nu + 1);
    int rc, rcl = 0, err;

    fuzz_init();
    if (!src)
        abort();
    scan_gen(&in, &f);
    for (i = 0; i < nu; i++)
        src[i] = (char)u[i];
    src[nu] = '\0';
    nu = strlen(src);
    if (nullop <= 1) {
        errno = 0;
        rc = nullop ? call(&f, src, NULL) : call(&f, NULL, f.fmt);
        FUZZ_ASSERT(rc == EOF);
        FUZZ_ASSERT(errno == ESNULLP);
        scan_unchanged(&f);
    } else if (u8 && !scan_u8_valid((const unsigned char *)src)) {
        errno = 0;
        rc = call(&f, src, f.fmt);
        FUZZ_ASSERT(rc == EOF);
        FUZZ_ASSERT(errno == EILSEQ);
        scan_unchanged(&f);
    } else {
        if (f.cmp)
            rcl = sscanf(src, f.lfmt, SCAN_LP(&f));
        errno = 0;
        rc = call(&f, src, f.fmt);
        err = errno;
        scan_debug(&f, u, nu, rc, err, rcl);
        scan_check(&f, rc, err, rcl, u, nu, 0);
    }
    free(src);
    scan_free(&f);
    return 0;
}

/* the input file in a private temp. directory, removed at exit */
static char scan_dir[64], scan_path[96];

static void scan_cleanup(void) {
    if (scan_path[0])
        unlink(scan_path);
    if (scan_dir[0])
        rmdir(scan_dir);
}

static const char *scan_write(const unsigned *u, size_t n) {
    FILE *o;
    size_t i;
    if (!scan_dir[0]) {
        strcpy(scan_dir, "/tmp/safec-fuzz-scanf-XXXXXX");
        if (!mkdtemp(scan_dir))
            abort();
        snprintf(scan_path, sizeof(scan_path), "%s/in", scan_dir);
        atexit(scan_cleanup);
    }
    o = fopen(scan_path, "wb");
    if (!o)
        abort();
    for (i = 0; i < n; i++)
        fputc((int)(u[i] & 0xff), o);
    fclose(o);
    return scan_path;
}

/* the rest of both streams is the same: nothing more consumed than libc */
static void scan_rest_cmp(FILE *a, FILE *b) {
    char ba[SCAN_MAXIN + 1], bb[SCAN_MAXIN + 1];
    size_t na = fread(ba, 1, sizeof(ba), a);
    size_t nb = fread(bb, 1, sizeof(bb), b);
    FUZZ_ASSERT(na == nb);
    FUZZ_ASSERT(!memcmp(ba, bb, na));
}

typedef int (*scan_file_fn)(scan_fmt *f, FILE *stream, const char *fmt);

/* fscanf_s-like on a file with the input, or with use_stdin scanf_s-like
   on stdin reopened to it */
static int scan_fuzz_file(const uint8_t *data, size_t size, scan_file_fn call,
                          int use_stdin) {
    fuzz_in in = {data, size};
    scan_fmt f;
    unsigned u[SCAN_MAXIN];
    unsigned nullop = fuzz_op(&in, 32);
    size_t nu = scan_input(&in, u, 0);
    const char *path;
    FILE *s, *l = NULL;
    int rc, rcl = 0, err;

    fuzz_init();
    scan_gen(&in, &f);
    path = scan_write(u, nu);
    if (use_stdin) {
        if (!freopen(path, "r", stdin))
            abort();
        s = stdin;
    } else {
        s = fopen(path, "r");
        if (!s)
            abort();
    }
    if (nullop <= 1 && (nullop || !use_stdin)) {
        errno = 0;
        rc = nullop ? call(&f, s, NULL) : call(&f, NULL, f.fmt);
        FUZZ_ASSERT(rc == EOF);
        FUZZ_ASSERT(errno == ESNULLP);
        scan_unchanged(&f);
    } else {
        if (f.cmp) {
            l = fopen(path, "r");
            if (!l)
                abort();
            rcl = fscanf(l, f.lfmt, SCAN_LP(&f));
        }
        errno = 0;
        rc = call(&f, s, f.fmt);
        err = errno;
        scan_debug(&f, u, nu, rc, err, rcl);
        if (scan_check(&f, rc, err, rcl, u, nu, 0))
            scan_rest_cmp(s, l);
        if (l)
            fclose(l);
    }
    if (!use_stdin)
        fclose(s);
    scan_free(&f);
    return 0;
}

#ifndef SAFECLIB_DISABLE_WCHAR
static void scan_widen(wchar_t *w, const char *s) {
    while ((*w++ = (wchar_t)(unsigned char)*s++))
        ;
}

typedef int (*scan_wstr_fn)(scan_fmt *f, const wchar_t *src,
                            const wchar_t *fmt);

/* swscanf_s-like: scans the wide string src */
static int scan_fuzz_wstr(const uint8_t *data, size_t size, scan_wstr_fn call) {
    fuzz_in in = {data, size};
    scan_fmt f;
    unsigned u[SCAN_MAXIN];
    unsigned nullop = fuzz_op(&in, 32);
    size_t i, nu = scan_input(&in, u, 1);
    wchar_t *src = (wchar_t *)malloc((nu + 1) * sizeof(wchar_t));
    wchar_t wfmt[sizeof(f.fmt)], wlfmt[sizeof(f.lfmt)];
    int rc, rcl = 0, err;

    fuzz_init();
    if (!src)
        abort();
    scan_gen(&in, &f);
    for (i = 0; i < nu; i++)
        src[i] = (wchar_t)u[i];
    src[nu] = L'\0';
    nu = wcslen(src);
    scan_widen(wfmt, f.fmt);
    scan_widen(wlfmt, f.lfmt);
    if (nullop <= 1) {
        errno = 0;
        rc = nullop ? call(&f, src, NULL) : call(&f, NULL, wfmt);
        FUZZ_ASSERT(rc == EOF);
        FUZZ_ASSERT(errno == ESNULLP);
        scan_unchanged(&f);
    } else {
        if (f.cmp)
            rcl = swscanf(src, wlfmt, SCAN_LP(&f));
        errno = 0;
        rc = call(&f, src, wfmt);
        err = errno;
        scan_debug(&f, u, nu, rc, err, rcl);
        scan_check(&f, rc, err, rcl, u, nu, 1);
    }
    free(src);
    scan_free(&f);
    return 0;
}

static void scan_wrest_cmp(FILE *a, FILE *b) {
    wint_t ca, cb;
    do {
        ca = fgetwc(a);
        cb = fgetwc(b);
        FUZZ_ASSERT(ca == cb);
    } while (ca != WEOF);
}

typedef int (*scan_wfile_fn)(scan_fmt *f, FILE *stream, const wchar_t *fmt);

/* fwscanf_s-like on a file with the input, or wscanf_s-like on stdin */
static int scan_fuzz_wfile(const uint8_t *data, size_t size, scan_wfile_fn call,
                           int use_stdin) {
    fuzz_in in = {data, size};
    scan_fmt f;
    unsigned u[SCAN_MAXIN];
    unsigned nullop = fuzz_op(&in, 32);
    size_t nu = scan_input(&in, u, 0);
    wchar_t wfmt[sizeof(f.fmt)], wlfmt[sizeof(f.lfmt)];
    const char *path;
    FILE *s, *l = NULL;
    int rc, rcl = 0, err;

    fuzz_init();
    scan_gen(&in, &f);
    f.wstream = 1;
    scan_widen(wfmt, f.fmt);
    scan_widen(wlfmt, f.lfmt);
    path = scan_write(u, nu);
    if (use_stdin) {
        if (!freopen(path, "r", stdin))
            abort();
        s = stdin;
    } else {
        s = fopen(path, "r");
        if (!s)
            abort();
    }
    if (nullop <= 1 && (nullop || !use_stdin)) {
        errno = 0;
        rc = nullop ? call(&f, s, NULL) : call(&f, NULL, wfmt);
        FUZZ_ASSERT(rc == EOF);
        FUZZ_ASSERT(errno == ESNULLP);
        scan_unchanged(&f);
    } else {
        if (f.cmp) {
            l = fopen(path, "r");
            if (!l)
                abort();
            rcl = fwscanf(l, wlfmt, SCAN_LP(&f));
        }
        errno = 0;
        rc = call(&f, s, wfmt);
        err = errno;
        scan_debug(&f, u, nu, rc, err, rcl);
        if (scan_check(&f, rc, err, rcl, u, nu, 1))
            scan_wrest_cmp(s, l);
        if (l)
            fclose(l);
    }
    if (!use_stdin)
        fclose(s);
    scan_free(&f);
    return 0;
}
#endif /* SAFECLIB_DISABLE_WCHAR */

#endif /* FUZZ_SCANF_H */
