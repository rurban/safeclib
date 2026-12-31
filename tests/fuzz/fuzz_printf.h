/* Format and argument generator for the printf harnesses, see fuzz.h.
 *
 * A format consists of literals, %% and up to two units. Each unit passes
 * the argument tuple (int a, int b, T v) with T one of the pf_class types.
 * The main conversion of the unit consumes v, and a and b as its '*' width
 * and precision, or else they are consumed by %d/%i/%c conversions before
 * it. So the variadic arguments always match the format, and
 * PF_DISPATCH() calls the function with the C types of both units.
 *
 * The expected output is composed of the libc snprintf()/swprintf() output
 * of each conversion on its own, with the implementation-defined %p of the
 * safeclib printf engine (zero-padded uppercase hex of the pointer size).
 * The format runs in the C.UTF-8 locale, if available.
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef FUZZ_PRINTF_H
#define FUZZ_PRINTF_H

#include "fuzz.h"
#include <float.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#ifdef SAFECLIB_ENABLE_U8
#include "safe_u8_lib.h"
#endif

/* the C types of the unit values */
enum {
    PF_INT,
    PF_UINT,
    PF_LONG,
    PF_ULONG,
    PF_LLONG,
    PF_ULLONG,
    PF_DBL,
    PF_LDBL,
    PF_STR,
    PF_WSTR,
    PF_PTR,
    PF_NINT, /* the %n pointers */
    PF_NSCHAR,
    PF_NSHORT,
    PF_NLONG,
    PF_NLLONG,
    PF_NCLASS
};

typedef union {
    int i;
    unsigned u;
    long l;
    unsigned long ul;
    long long ll;
    unsigned long long ull;
    double d;
    long double ld;
    char *s;
    wchar_t *ws;
    void *p;
    int *ni;
    signed char *nsc;
    short *ns;
    long *nl;
    long long *nll;
} pf_val;

/* the arguments of one unit */
typedef struct {
    int cls;
    int a, b;
    pf_val v;
} pf_args;

enum { PF_LIT, PF_CONV, PF_BAD };

typedef struct {
    int kind;
    char conv;             /* the conversion character, '%' for %% */
    int cls;               /* of v */
    int nstars;            /* the '*' arguments before v */
    int star[2];           /* their values */
    int left, alt;         /* the '-' and '#' flags, for %p */
    int plus, zero;        /* the '+' and '0' flags, for nan and inf */
    long long width, prec; /* effective, -1 when none */
    int huge;              /* width or precision above INT_MAX - 33: an error */
    pf_val v;
    size_t off, len;   /* of the literal or spec in fmt */
    size_t woff, wlen; /* of the literal or spec in wfmt */
} pf_piece;

/* generator options */
#define PF_WIDE 1   /* wide literals, %s args stay terminated */
#define PF_LIBC 2   /* forwarded to libc: no NULL %s args, no invalid specs */
#define PF_STREAM 4 /* no width or precision above 70 */

/* the models of the expected output */
#define PF_SAFEC 0 /* the safeclib printf engine */
#define PF_LIBCN 1 /* libc vsnprintf */

#define PF_FMTMAX 512
#define PF_MAXPIECES 40
/* pf_expect() results besides 0 and -errno */
#define PF_NOSPC 1
#define PF_ANYERR 2

typedef struct {
    int opts;
    int has_n;
    int np;
    int nmem;
    pf_args u[2];
    pf_piece p[PF_MAXPIECES];
    void *mem[2];
    char fmt[PF_FMTMAX];
    size_t flen;
    wchar_t wfmt[PF_FMTMAX];
    size_t wflen;
} pf_gen;

/* the targets of %n, never written */
static union {
    int i;
    signed char sc;
    short s;
    long l;
    long long ll;
} pf_sink;

/* z, j and t are long on LP64, else they are not generated */
#define PF_ZJT_LONG                                                            \
    (_Generic((size_t)0, unsigned long: 1, default: 0) &&                      \
     _Generic((intmax_t)0, long: 1, default: 0) &&                             \
     _Generic((ptrdiff_t)0, long: 1, default: 0))

static inline void pf_init(void) {
    static int done;
    fuzz_init();
    if (!done) {
        if (!setlocale(LC_ALL, "C.UTF-8"))
            setlocale(LC_ALL, "C");
        done = 1;
    }
}

static inline void pf_addc(pf_gen *g, char c) {
    if (g->flen < PF_FMTMAX - 1)
        g->fmt[g->flen++] = c;
    if (g->wflen < PF_FMTMAX - 1)
        g->wfmt[g->wflen++] = (wchar_t)(unsigned char)c;
}

static inline void pf_adds(pf_gen *g, const char *s) {
    while (*s)
        pf_addc(g, *s++);
}

static inline pf_piece *pf_piece_new(pf_gen *g, int kind) {
    pf_piece *p = &g->p[g->np++];
    memset(p, 0, sizeof(*p));
    p->kind = kind;
    p->off = g->flen;
    p->woff = g->wflen;
    return p;
}

static inline void pf_piece_end(pf_gen *g, pf_piece *p) {
    p->len = g->flen - p->off;
    p->wlen = g->wflen - p->woff;
}

/* 0-3 literal chars, or %% */
static inline void pf_literal(fuzz_in *in, pf_gen *g) {
    unsigned i, n = fuzz_op(in, 6);
    pf_piece *p;
    if (g->np >= PF_MAXPIECES - 1 || g->flen > PF_FMTMAX - 80)
        return;
    if (n == 5) {
        p = pf_piece_new(g, PF_CONV);
        p->conv = '%';
        pf_adds(g, "%%");
        pf_piece_end(g, p);
        return;
    }
    if (n > 3 || !n)
        return;
    p = pf_piece_new(g, PF_LIT);
    for (i = 0; i < n; i++) {
        if (g->opts & PF_WIDE) {
            wchar_t wc = fuzz_wchar(in);
            g->wfmt[g->wflen++] = (wc && wc != L'%') ? wc : L'q';
        } else {
            char c = fuzz_char(in);
            g->fmt[g->flen++] = (c && c != '%') ? c : 'q';
        }
    }
    pf_piece_end(g, p);
}

static inline int pf_int(fuzz_in *in) {
    static const int sp[] = {0,       1,       -1,     7,       42,
                             -42,     127,     -128,   255,     256,
                             0x7fff,  -0x8000, 0xffff, 1000000, INT_MAX,
                             INT_MIN, 'a',     0xe4,   0x20ac,  0xd800};
    uint8_t c = fuzz_u8(in);
    if (c < 0xc0)
        return sp[c % (sizeof(sp) / sizeof(*sp))];
    return (int)fuzz_u32(in);
}

static inline unsigned long long pf_u64(fuzz_in *in) {
    static const unsigned long long sp[] = {0,
                                            1,
                                            (unsigned long long)-1,
                                            42,
                                            (unsigned long long)-42,
                                            0x7fffffff,
                                            0x80000000,
                                            0xffffffff,
                                            0x100000000ULL,
                                            0x7fffffffffffffffULL,
                                            0x8000000000000000ULL,
                                            1234567890123456789ULL};
    uint8_t c = fuzz_u8(in);
    if (c < 0x80)
        return sp[c % (sizeof(sp) / sizeof(*sp))];
    if (c < 0xc0)
        return (unsigned long long)(long long)pf_int(in);
    return fuzz_u32(in) | ((unsigned long long)fuzz_u32(in) << 32);
}

static inline double pf_double(fuzz_in *in) {
    static const double sp[] = {
        0.0,      -0.0,      1.0,    -1.0,    0.5,          1.5,
        2.5,      -2.5,      0.1,    1.0 / 3, 0.999,        9.995,
        1e9,      1e9 + 0.5, 1e10,   -1e10,   1e20,         1e300,
        1e-5,     1e-300,    5e-324, DBL_MAX, DBL_MIN,      123.456,
        0.05,     0.005,     1.005,  1e-10,   4294967296.5, 2147483647.75,
        INFINITY, -INFINITY, NAN,    -NAN};
    uint8_t c = fuzz_u8(in);
    if (c < 0x80)
        return sp[c % (sizeof(sp) / sizeof(*sp))];
    if (c < 0xc0)
        return (double)(int16_t)fuzz_u16(in) /
               (double)(1U << (fuzz_u8(in) % 16));
    {
        uint64_t u = pf_u64(in);
        double d;
        memcpy(&d, &u, sizeof(d));
        return d;
    }
}

static inline long double pf_ldouble(fuzz_in *in) {
    static const long double sp[] = {
        LDBL_MAX, -LDBL_MAX, LDBL_MIN, LDBL_MAX / 3, 0.1L, 1.0L / 3, 2.5L};
    uint8_t c = fuzz_u8(in);
    if (c < 0x40)
        return sp[c % (sizeof(sp) / sizeof(*sp))];
    if (c < 0x80)
        return (long double)pf_double(in) * (long double)pf_double(in);
    return (long double)pf_double(in);
}

/* the sizes of the big width and precision lists: none, the large ones,
   or also those overflowing int */
#define PF_BIG_NONE 0
#define PF_BIG_LARGE 3
#define PF_BIG_ALL 6

/* a width or precision of '*' */
static inline int pf_star(fuzz_in *in, unsigned big) {
    static const int sp[] = {4100, -4100, 70000, INT_MIN, INT_MAX, -INT_MAX};
    uint8_t c = fuzz_u8(in);
    if (big && c >= 0xf8)
        return sp[(c & 7) % big];
    return (int)(c % 91) - 20;
}

/* appends a decimal width (nonzero) or precision, returns its value */
static inline unsigned long long pf_number(fuzz_in *in, pf_gen *g, unsigned big,
                                           int width) {
    static const char *const bigs[] = {
        "4100", "65537", "70000", "2147483647", "4294967297", "99999999999"};
    char buf[24];
    const char *s;
    if (big && fuzz_op(in, 8) == 0) {
        s = bigs[fuzz_op(in, big)];
    } else {
        unsigned v = (unsigned)fuzz_size(in, 70);
        if (width && !v)
            v = 1;
        snprintf(buf, sizeof(buf),
                 (!width && fuzz_op(in, 4) == 0) ? "0%u" : "%u", v);
        s = buf;
    }
    pf_adds(g, s);
    return strtoull(s, NULL, 10);
}

/* an int conversion consuming the int i */
static inline void pf_int_conv(fuzz_in *in, pf_gen *g, int i) {
    static const char *const lens[] = {"", "", "hh", "h"};
    pf_piece *p = pf_piece_new(g, PF_CONV);
    unsigned m = fuzz_u8(in);
    unsigned k, nf = fuzz_op(in, 3);
    p->cls = PF_INT;
    p->v.i = i;
    p->conv = (m & 3) == 3 ? 'c' : (m & 1) ? 'i' : 'd';
    pf_addc(g, '%');
    for (k = 0; k < nf; k++)
        pf_addc(g, p->conv == 'c' ? '-' : "-+ 0"[fuzz_op(in, 4)]);
    if (fuzz_bool(in))
        pf_number(in, g, 0, 1);
    if (p->conv != 'c') {
        if (fuzz_bool(in)) {
            pf_addc(g, '.');
            pf_number(in, g, 0, 0);
        }
        pf_adds(g, lens[(m >> 2) & 3]);
    }
    pf_addc(g, p->conv);
    pf_piece_end(g, p);
}

/* malloc'ed n chars or wide chars, terminated or not */
static inline void *pf_string(fuzz_in *in, pf_gen *g, int wide, size_t n,
                              int terminate) {
    void *s;
#ifndef SAFECLIB_DISABLE_WCHAR
    if (wide)
        s = fuzz_wcs(in, n, terminate);
    else
#else
    (void)wide;
#endif
        s = fuzz_str(in, n, terminate);
    g->mem[g->nmem++] = s;
    return s;
}

/* one unit into u: int consumers, then the main conversion */
static inline void pf_unit(fuzz_in *in, pf_gen *g, pf_args *u) {
    static const char convs[] = "diuxXobcspfFeEgGaAnddiuxsf";
    static const char *const lens[] = {"", "hh", "h", "l", "ll", "z", "j", "t"};
    static const int scls[] = {PF_INT,   PF_INT,  PF_INT,  PF_LONG,
                               PF_LLONG, PF_LONG, PF_LONG, PF_LONG};
    static const int ncls[] = {PF_NINT,   PF_NSCHAR, PF_NSHORT, PF_NLONG,
                               PF_NLLONG, PF_NLONG,  PF_NLONG,  PF_NLONG};
    /* no output of gigabytes, and libc swprintf would malloc them */
    const unsigned big = (g->opts & PF_STREAM) ? PF_BIG_NONE
                         : (g->opts & PF_WIDE) ? PF_BIG_LARGE
                                               : PF_BIG_ALL;
    const int safec = !(g->opts & (PF_LIBC | PF_WIDE));
    char conv = convs[fuzz_op(in, sizeof(convs) - 1)];
    unsigned lm = fuzz_op(in, PF_ZJT_LONG ? 8 : 5);
    const char *fl = "-", *len = "";
    int prec_ok = 1, width_ok = 1, cls = PF_INT;
    int wmode, pmode, k, nf;
    int has_w = 0, has_p = 0, wstar = 0, pstar = 0;
    long long wv = 0, pv = -1;
    char specbuf[24];
    pf_piece *p;

    if (conv == 'n' && fuzz_op(in, 4))
        conv = 'd';
    switch (conv) {
    case 'd':
    case 'i':
        fl = "-+ 0";
        len = lens[lm];
        cls = scls[lm];
        break;
    case 'u':
    case 'x':
    case 'X':
    case 'o':
    case 'b':
        fl = conv == 'u' ? "-+ 0" : "-+ 0#";
        len = lens[lm];
        cls = scls[lm] + 1; /* the unsigned class */
        break;
    case 'c':
        prec_ok = 0;
        len = (lm & 1) ? "l" : "";
        cls = (lm & 1) ? PF_UINT : PF_INT;
        break;
    case 's':
        len = (lm & 1) ? "l" : "";
        cls = (lm & 1) ? PF_WSTR : PF_STR;
        break;
    case 'p':
        fl = safec ? "-#" : "-";
        prec_ok = 0;
        width_ok = !safec;
        cls = PF_PTR;
        break;
    case 'n':
        fl = "-";
        prec_ok = 0;
        len = lens[lm];
        cls = ncls[lm];
        break;
    default: /* floating */
        fl = "-+ #0";
        len = (lm % 3 == 1) ? "l" : (lm % 3 == 2) ? "L" : "";
        cls = (lm % 3 == 2) ? PF_LDBL : PF_DBL;
        break;
    }

    wmode = width_ok ? (int)fuzz_op(in, 8) : 0;
    pmode = prec_ok ? (int)fuzz_op(in, 8) : 0;
    wstar = wmode == 6;
    pstar = pmode == 6;
    /* the ints not consumed by '*' */
    u->a = pf_int(in);
    u->b = pf_int(in);
    if (!(wstar && pstar)) {
        pf_literal(in, g);
        pf_int_conv(in, g, u->a);
    }
    if (!wstar && !pstar) {
        pf_literal(in, g);
        pf_int_conv(in, g, u->b);
    }
    pf_literal(in, g);

    p = pf_piece_new(g, PF_CONV);
    p->conv = conv;
    p->cls = cls;
    u->cls = cls;
    pf_addc(g, '%');
    nf = (int)fuzz_op(in, 4);
    for (k = 0; k < nf; k++) {
        char f = fl[fuzz_op(in, (unsigned)strlen(fl))];
        if (f == '-')
            p->left = 1;
        else if (f == '#')
            p->alt = 1;
        else if (f == '+')
            p->plus = 1;
        else if (f == '0')
            p->zero = 1;
        pf_addc(g, f);
    }
    if (wstar) {
        int w = pf_star(in, big);
        pf_addc(g, '*');
        p->star[p->nstars++] = w;
        has_w = 1;
        wv = w < 0 ? -(long long)w : w;
        if (w < 0)
            p->left = 1;
        if (pstar)
            u->a = w;
        else
            u->b = w;
    } else if (wmode >= 4) {
        has_w = 1;
        wv = (long long)pf_number(in, g, wmode == 7 ? big : 0, 1);
    }
    if (pstar) {
        int pr = pf_star(in, big);
        pf_adds(g, ".*");
        p->star[p->nstars++] = pr;
        has_p = pr >= 0;
        pv = pr;
        u->b = pr;
    } else if (pmode == 4) {
        pf_addc(g, '.');
        has_p = 1;
        pv = 0;
    } else if (pmode >= 5) {
        pf_addc(g, '.');
        has_p = 1;
        pv = (long long)pf_number(in, g, pmode == 7 ? big : 0, 0);
    }
    snprintf(specbuf, sizeof(specbuf), "%s%c", len, conv);
    pf_adds(g, specbuf);
    pf_piece_end(g, p);
    p->huge = (has_w && wv > INT_MAX - 33) || (has_p && pv > INT_MAX - 33);
    p->width = has_w ? wv : -1;
    p->prec = has_p ? pv : -1;

    switch (cls) {
    case PF_INT:
        u->v.i = pf_int(in);
        break;
    case PF_UINT:
        u->v.u = (unsigned)pf_int(in);
        break;
    case PF_LONG:
        u->v.l = (long)pf_u64(in);
        break;
    case PF_ULONG:
        u->v.ul = (unsigned long)pf_u64(in);
        break;
    case PF_LLONG:
        u->v.ll = (long long)pf_u64(in);
        break;
    case PF_ULLONG:
        u->v.ull = pf_u64(in);
        break;
    /* the exact decimal digits of huge and tiny values are slow: mostly
       their mantissa */
    case PF_DBL:
        u->v.d = pf_double(in);
        if (isfinite(u->v.d) && u->v.d != 0.0 &&
            (fabs(u->v.d) > 1e40 || fabs(u->v.d) < 1e-40) && fuzz_op(in, 8))
            u->v.d = frexp(u->v.d, &k) * 1e20;
        break;
    case PF_LDBL:
        u->v.ld = pf_ldouble(in);
        if (isfinite(u->v.ld) && u->v.ld != 0.0L &&
            (fabsl(u->v.ld) > 1e40L || fabsl(u->v.ld) < 1e-40L) &&
            fuzz_op(in, 8))
            u->v.ld = frexpl(u->v.ld, &k) * 1e20L;
        break;
    case PF_STR:
    case PF_WSTR: {
        size_t n = fuzz_size(in, 12);
        unsigned m = fuzz_op(in, 16);
        /* unterminated only when the precision bounds it (C11), and %s
           of the wide functions converts until NUL. Not with precision 0,
           which the ASan printf interceptor of the model misreads. */
        int term = !(has_p && pv > 0 && (size_t)pv <= n && (m & 1) &&
                     !((g->opts & PF_WIDE) && cls == PF_STR));
        if (m == 0 && safec)
            u->v.p = NULL;
        else
            u->v.p = pf_string(in, g, cls == PF_WSTR, n + term, term);
        break;
    }
    case PF_PTR:
        u->v.p = (void *)(uintptr_t)pf_u64(in);
        break;
    case PF_NINT:
        u->v.ni = &pf_sink.i;
        break;
    case PF_NSCHAR:
        u->v.nsc = &pf_sink.sc;
        break;
    case PF_NSHORT:
        u->v.ns = &pf_sink.s;
        break;
    case PF_NLONG:
        u->v.nl = &pf_sink.l;
        break;
    default:
        u->v.nll = &pf_sink.ll;
        break;
    }
    p->v = u->v;
    if (conv == 'n')
        g->has_n = 1;
}

/* fills g from the input: literals, %% and up to 2 units, and for the
   safeclib engine rarely an invalid spec at the end */
static inline void pf_gen_init(fuzz_in *in, pf_gen *g, int opts) {
    static const char *const bad[] = {"%",   "%l",  "%-5", "%y", "%Ld",
                                      "%Lx", "%ll", "%.",  "%C", "%S"};
    unsigned i, nunits = fuzz_op(in, 3);
    memset(g, 0, offsetof(pf_gen, p));
    g->flen = g->wflen = 0;
    g->opts = opts;
    g->u[0].cls = g->u[1].cls = PF_INT;
    pf_literal(in, g);
    for (i = 0; i < nunits; i++)
        pf_unit(in, g, &g->u[i]);
    pf_literal(in, g);
    if (!(opts & (PF_LIBC | PF_WIDE)) && fuzz_op(in, 32) == 0) {
        pf_piece *p = pf_piece_new(g, PF_BAD);
        pf_adds(g, bad[fuzz_op(in, sizeof(bad) / sizeof(*bad))]);
        pf_piece_end(g, p);
    }
    g->fmt[g->flen] = '\0';
    g->wfmt[g->wflen] = L'\0';
}

/* with PF_DEBUG=1 in the environment, dumps the format, the values, the
   result and the expected output to stderr */
static inline void pf_dump_bytes(const char *what, const char *s, size_t n) {
    size_t i;
    fprintf(stderr, "%s[%zu] \"", what, n);
    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c >= 0x20 && c < 0x7f && c != '\\' && c != '"')
            fputc(c, stderr);
        else
            fprintf(stderr, "\\x%02x", c);
    }
    fprintf(stderr, "\"\n");
}

static inline int pf_debug(void) {
    static int dbg = -1;
    if (dbg < 0)
        dbg = getenv("PF_DEBUG") != NULL;
    return dbg;
}

static inline void pf_dump(const pf_gen *g, int ret, const void *dest,
                           size_t dmax, int wide) {
    int i;
    if (!pf_debug())
        return;
    pf_dump_bytes("fmt", g->fmt, g->flen);
    if (wide) {
        fprintf(stderr, "wfmt \"");
        for (i = 0; i < (int)g->wflen; i++)
            fprintf(stderr,
                    g->wfmt[i] < 0x7f && g->wfmt[i] >= 0x20 ? "%lc" : "\\x{%x}",
                    (wint_t)g->wfmt[i]);
        fprintf(stderr, "\"\n");
    }
    for (i = 0; i < 2; i++) {
        const pf_args *u = &g->u[i];
        fprintf(stderr, "u%d: cls %d a %d b %d v 0x%llx %La", i, u->cls, u->a,
                u->b, u->v.ull,
                u->cls == PF_LDBL  ? u->v.ld
                : u->cls == PF_DBL ? (long double)u->v.d
                                   : 0.0L);
        fprintf(stderr, "\n");
    }
    for (i = 0; i < g->np; i++)
        fprintf(stderr, "piece %d: kind %d conv %c off %zu len %zu huge %d\n",
                i, g->p[i].kind, g->p[i].conv ? g->p[i].conv : '0', g->p[i].off,
                g->p[i].len, g->p[i].huge);
    fprintf(stderr, "ret %d dmax %zu\n", ret, dmax);
    if (dest && !wide)
        pf_dump_bytes("dest", (const char *)dest, dmax < 4200 ? dmax : 0);
}

static inline void pf_gen_free(pf_gen *g) {
    int i;
    for (i = 0; i < g->nmem; i++)
        free(g->mem[i]);
}

#define PF_ARGS_0(x) (x).a, (x).b, (x).v.i
#define PF_ARGS_1(x) (x).a, (x).b, (x).v.u
#define PF_ARGS_2(x) (x).a, (x).b, (x).v.l
#define PF_ARGS_3(x) (x).a, (x).b, (x).v.ul
#define PF_ARGS_4(x) (x).a, (x).b, (x).v.ll
#define PF_ARGS_5(x) (x).a, (x).b, (x).v.ull
#define PF_ARGS_6(x) (x).a, (x).b, (x).v.d
#define PF_ARGS_7(x) (x).a, (x).b, (x).v.ld
#define PF_ARGS_8(x) (x).a, (x).b, (x).v.s
#define PF_ARGS_9(x) (x).a, (x).b, (x).v.ws
#define PF_ARGS_10(x) (x).a, (x).b, (x).v.p
#define PF_ARGS_11(x) (x).a, (x).b, (x).v.ni
#define PF_ARGS_12(x) (x).a, (x).b, (x).v.nsc
#define PF_ARGS_13(x) (x).a, (x).b, (x).v.ns
#define PF_ARGS_14(x) (x).a, (x).b, (x).v.nl
#define PF_ARGS_15(x) (x).a, (x).b, (x).v.nll
#define PF_CASE(r, c1, c2, u1, u2)                                             \
    case c1 *PF_NCLASS + c2:                                                   \
        r = PF_CALL(PF_ARGS_##c1(u1), PF_ARGS_##c2(u2));                       \
        break;
#define PF_ROW(r, c1, u1, u2)                                                  \
    PF_CASE(r, c1, 0, u1, u2)                                                  \
    PF_CASE(r, c1, 1, u1, u2)                                                  \
    PF_CASE(r, c1, 2, u1, u2)                                                  \
    PF_CASE(r, c1, 3, u1, u2)                                                  \
    PF_CASE(r, c1, 4, u1, u2)                                                  \
    PF_CASE(r, c1, 5, u1, u2)                                                  \
    PF_CASE(r, c1, 6, u1, u2)                                                  \
    PF_CASE(r, c1, 7, u1, u2)                                                  \
    PF_CASE(r, c1, 8, u1, u2)                                                  \
    PF_CASE(r, c1, 9, u1, u2)                                                  \
    PF_CASE(r, c1, 10, u1, u2)                                                 \
    PF_CASE(r, c1, 11, u1, u2)                                                 \
    PF_CASE(r, c1, 12, u1, u2)                                                 \
    PF_CASE(r, c1, 13, u1, u2)                                                 \
    PF_CASE(r, c1, 14, u1, u2)                                                 \
    PF_CASE(r, c1, 15, u1, u2)
/* r = PF_CALL(<the args of the units u1 and u2>), with PF_CALL(...) defined
   by the harness */
#define PF_DISPATCH(r, u1, u2)                                                 \
    do {                                                                       \
        switch ((u1).cls * PF_NCLASS + (u2).cls) {                             \
            PF_ROW(r, 0, u1, u2)                                               \
            PF_ROW(r, 1, u1, u2)                                               \
            PF_ROW(r, 2, u1, u2)                                               \
            PF_ROW(r, 3, u1, u2)                                               \
            PF_ROW(r, 4, u1, u2)                                               \
            PF_ROW(r, 5, u1, u2)                                               \
            PF_ROW(r, 6, u1, u2)                                               \
            PF_ROW(r, 7, u1, u2)                                               \
            PF_ROW(r, 8, u1, u2)                                               \
            PF_ROW(r, 9, u1, u2)                                               \
            PF_ROW(r, 10, u1, u2)                                              \
            PF_ROW(r, 11, u1, u2)                                              \
            PF_ROW(r, 12, u1, u2)                                              \
            PF_ROW(r, 13, u1, u2)                                              \
            PF_ROW(r, 14, u1, u2)                                              \
            PF_ROW(r, 15, u1, u2)                                              \
        default:                                                               \
            abort();                                                           \
        }                                                                      \
    } while (0)

/* PRINTF(out, cap, spec, <the star args and the value of the piece p>) */
#define PF_PIECE_CALL(PRINTF, out, cap, spec, pc, val)                         \
    ((pc)->nstars == 2                                                         \
         ? PRINTF(out, cap, spec, (pc)->star[0], (pc)->star[1], val)           \
     : (pc)->nstars == 1 ? PRINTF(out, cap, spec, (pc)->star[0], val)          \
                         : PRINTF(out, cap, spec, val))
#define PF_PIECE_SWITCH(PRINTF, out, cap, spec, pc)                            \
    switch ((pc)->cls) {                                                       \
    case PF_INT:                                                               \
        return PF_PIECE_CALL(PRINTF, out, cap, spec, pc, (pc)->v.i);           \
    case PF_UINT:                                                              \
        return PF_PIECE_CALL(PRINTF, out, cap, spec, pc, (pc)->v.u);           \
    case PF_LONG:                                                              \
        return PF_PIECE_CALL(PRINTF, out, cap, spec, pc, (pc)->v.l);           \
    case PF_ULONG:                                                             \
        return PF_PIECE_CALL(PRINTF, out, cap, spec, pc, (pc)->v.ul);          \
    case PF_LLONG:                                                             \
        return PF_PIECE_CALL(PRINTF, out, cap, spec, pc, (pc)->v.ll);          \
    case PF_ULLONG:                                                            \
        return PF_PIECE_CALL(PRINTF, out, cap, spec, pc, (pc)->v.ull);         \
    case PF_DBL:                                                               \
        return PF_PIECE_CALL(PRINTF, out, cap, spec, pc, (pc)->v.d);           \
    case PF_LDBL:                                                              \
        return PF_PIECE_CALL(PRINTF, out, cap, spec, pc, (pc)->v.ld);          \
    case PF_STR:                                                               \
        return PF_PIECE_CALL(PRINTF, out, cap, spec, pc, (pc)->v.s);           \
    case PF_WSTR:                                                              \
        return PF_PIECE_CALL(PRINTF, out, cap, spec, pc, (pc)->v.ws);          \
    case PF_PTR:                                                               \
        return PF_PIECE_CALL(PRINTF, out, cap, spec, pc, (pc)->v.p);           \
    default:                                                                   \
        abort();                                                               \
    }

/* libc snprintf of the conversion p alone */
static inline int pf_snprintf(char *out, size_t cap, const char *spec,
                              const pf_piece *p) {
    PF_PIECE_SWITCH(snprintf, out, cap, spec, p)
}

typedef struct {
    char *s;
    size_t n, cap;
    /* the spans of the own %f output of safeclib, with their precision */
    int nfz;
    size_t fz_off[2], fz_len[2];
    int fz_prec[2];
} pf_buf;

static inline char *pf_buf_reserve(pf_buf *b, size_t n) {
    if (b->n + n + 1 > b->cap) {
        b->cap = (b->n + n + 1) * 2;
        b->s = (char *)realloc(b->s, b->cap);
        if (!b->s)
            abort();
    }
    return b->s + b->n;
}

/* Appends the expected narrow output of the format to e, piece by piece,
   as long as it stays within limit bytes. Returns 0, PF_NOSPC when a piece
   would exceed limit, or the error of the first failing piece: -ESNULLP
   for a NULL %s arg, -EILSEQ for unconvertible wide chars, -1 for an invalid
   spec, PF_ANYERR when any negative error is fine (huge output). %n is not
   handled here. */
static inline int pf_expect(const pf_gen *g, int model, size_t limit,
                            pf_buf *e) {
    int i;
    e->n = 0;
    e->nfz = 0;
    pf_buf_reserve(e, 0);
    for (i = 0; i < g->np; i++) {
        const pf_piece *p = &g->p[i];
        char spec[64];
        pf_piece q;
        int n;
        if (p->kind == PF_BAD)
            return -1;
        if (p->kind == PF_LIT) {
            if (e->n + p->len > limit)
                return PF_NOSPC;
            memcpy(pf_buf_reserve(e, p->len), g->fmt + p->off, p->len);
            e->n += p->len;
            continue;
        }
        if (p->conv == '%') {
            if (e->n + 1 > limit)
                return PF_NOSPC;
            *pf_buf_reserve(e, 1) = '%';
            e->n++;
            continue;
        }
        if (p->huge)
            return PF_ANYERR;
        if ((p->cls == PF_STR || p->cls == PF_WSTR) && !p->v.p)
            return -ESNULLP;
        if (model == PF_SAFEC && (p->cls == PF_DBL || p->cls == PF_LDBL)) {
            const long double v = p->cls == PF_DBL ? p->v.d : p->v.ld;
            if (v != v || isinf(v)) {
                /* the safeclib spelling: nan without sign, -inf, +inf with
                   '+', padded with spaces unless zero-padded */
                const int up = p->conv < 'a';
                char t[8];
                size_t tl, w;
                char *o;
                snprintf(t, sizeof(t), "%s%s",
                         v != v    ? ""
                         : v < 0   ? "-"
                         : p->plus ? "+"
                                   : "",
                         v != v ? (up ? "NAN" : "nan") : (up ? "INF" : "inf"));
                tl = strlen(t);
                w = (p->left || !p->zero) && p->width > (long long)tl
                        ? (size_t)p->width
                        : tl;
                if (e->n + w > limit)
                    return PF_NOSPC;
                o = pf_buf_reserve(e, w);
                memset(o, ' ', w);
                memcpy(p->left ? o : o + w - tl, t, tl);
                e->n += w;
                continue;
            }
            if (p->cls == PF_DBL && (p->conv == 'f' || p->conv == 'F') &&
                fabsl(v) <= 1e9L) {
                e->fz_off[e->nfz] = e->n;
                e->fz_prec[e->nfz] = p->prec < 0 ? 6 : (int)p->prec;
                e->nfz++;
            }
        }
        q = *p;
        if (model == PF_SAFEC && p->conv == 'p') {
            /* zero-padded to the pointer size, the alternate form 0X */
            snprintf(spec, sizeof(spec), "%%%s%s0%ulX", p->left ? "-" : "",
                     p->alt ? "#" : "", (unsigned)(sizeof(void *) * 2));
            q.cls = PF_ULONG;
            q.v.ul = (unsigned long)(uintptr_t)p->v.p;
        } else {
            memcpy(spec, g->fmt + p->off, p->len);
            spec[p->len] = '\0';
        }
        errno = 0;
        n = pf_snprintf(NULL, 0, spec, &q);
        if (n < 0)
            return errno == EILSEQ ? -EILSEQ : PF_ANYERR;
        if (e->n + (size_t)n > limit)
            return PF_NOSPC;
        pf_snprintf(pf_buf_reserve(e, (size_t)n), (size_t)n + 1, spec, &q);
        if (e->nfz && e->fz_off[e->nfz - 1] == e->n)
            e->fz_len[e->nfz - 1] = (size_t)n;
        e->n += (size_t)n;
    }
    return 0;
}

/* the number in the span s of len bytes */
static inline double pf_strtod(const char *s, size_t len) {
    char t[48];
    while (len && *s == ' ') {
        s++;
        len--;
    }
    if (len >= sizeof(t))
        len = sizeof(t) - 1;
    memcpy(t, s, len);
    t[len] = '\0';
    return strtod(t, NULL);
}

/* the first n bytes of the output a match the expected e: exactly, but the
   own %f of safeclib may round differently than libc in the last printed
   digit, with the same length */
static inline int pf_match(const char *a, const pf_buf *e, size_t n) {
    size_t pos = 0;
    int k, d;
    for (k = 0; k < e->nfz; k++) {
        const size_t off = e->fz_off[k], len = e->fz_len[k];
        double tol = 1.01; /* one unit in the last digit */
        for (d = 0; d < e->fz_prec[k]; d++)
            tol /= 10;
        if (off >= n)
            break;
        if (memcmp(a + pos, e->s + pos, off - pos))
            return 0;
        if (off + len > n) /* truncated */
            return 1;
        if (memcmp(a + off, e->s + off, len) &&
            fabs(pf_strtod(a + off, len) - pf_strtod(e->s + off, len)) > tol)
            return 0;
        pos = off + len;
    }
    return !memcmp(a + pos, e->s + pos, n - pos);
}

#ifndef SAFECLIB_DISABLE_WCHAR
/* libc swprintf of the conversion p alone */
static inline int pf_swprintf(wchar_t *out, size_t cap, const wchar_t *spec,
                              const pf_piece *p) {
    PF_PIECE_SWITCH(swprintf, out, cap, spec, p)
}

typedef struct {
    wchar_t *s;
    size_t n, cap;
} pf_wbuf;

static inline wchar_t *pf_wbuf_reserve(pf_wbuf *b, size_t n) {
    if (b->n + n + 1 > b->cap) {
        b->cap = (b->n + n + 1) * 2;
        b->s = (wchar_t *)realloc(b->s, b->cap * sizeof(wchar_t));
        if (!b->s)
            abort();
    }
    return b->s + b->n;
}

/* the expected wide output of the format in e; 0 or PF_ANYERR */
static inline int pf_wexpect(const pf_gen *g, pf_wbuf *e) {
    int i;
    e->n = 0;
    pf_wbuf_reserve(e, 0);
    for (i = 0; i < g->np; i++) {
        const pf_piece *p = &g->p[i];
        wchar_t spec[64];
        size_t k;
        int n;
        if (p->kind == PF_LIT) {
            wmemcpy(pf_wbuf_reserve(e, p->wlen), g->wfmt + p->woff, p->wlen);
            e->n += p->wlen;
            continue;
        }
        if (p->conv == '%') {
            *pf_wbuf_reserve(e, 1) = L'%';
            e->n++;
            continue;
        }
        if (p->huge)
            return PF_ANYERR;
        wmemcpy(spec, g->wfmt + p->woff, p->wlen);
        spec[p->wlen] = L'\0';
        /* -1 when it does not fit, or on errors: retry larger */
        for (k = 8192;; k *= 8) {
            n = pf_swprintf(pf_wbuf_reserve(e, k), k + 1, spec, p);
            if (n >= 0 || k > 300000)
                break;
        }
        if (n < 0)
            return PF_ANYERR;
        e->n += (size_t)n;
    }
    return 0;
}

/* e as multibyte string in m; -1 if not convertible */
static inline int pf_wcs2mbs(const pf_wbuf *e, pf_buf *m) {
    mbstate_t st;
    size_t i;
    memset(&st, 0, sizeof(st));
    m->n = 0;
    pf_buf_reserve(m, 0);
    for (i = 0; i < e->n; i++) {
        size_t k = wcrtomb(pf_buf_reserve(m, MB_LEN_MAX), e->s[i], &st);
        if (k == (size_t)-1)
            return -1;
        m->n += k;
    }
    return 0;
}
#endif

/* Checks the result of the string printf functions: SAFEC engine,
   truncating with ret == dmax when the output just fits without the NUL
   (snprintf_s), or failing with ESNOSPC then (sprintf_s). */
static inline void pf_check_str(const pf_gen *g, int sprintf_like,
                                const char *dest, const char *fmt, rsize_t dmax,
                                const char *buf, const char *orig, size_t dsz,
                                int ret) {
    pf_buf e = {NULL, 0, 0};
    size_t i;
    int rc;
    if (!dest || !fmt) {
        FUZZ_ASSERT(ret == -ESNULLP);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
        return;
    }
    if (dmax == 0) {
        FUZZ_ASSERT(ret == -ESZEROL);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
        return;
    }
    if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(ret == -ESLEMAX);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
        return;
    }
    pf_dump(g, ret, dest, dmax, 0);
    FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
    /* %n is rejected before any output */
    rc = g->has_n ? -EINVAL : pf_expect(g, PF_SAFEC, dmax, &e);
    if (pf_debug()) {
        fprintf(stderr, "expect rc %d ", rc);
        pf_dump_bytes("e", e.s, e.n);
    }
    if (rc == 0 && sprintf_like && e.n == dmax)
        rc = PF_NOSPC;
    if (rc == 0) {
        FUZZ_ASSERT(ret == (int)e.n);
        if (e.n < dmax) {
            FUZZ_ASSERT(pf_match(dest, &e, e.n));
            for (i = e.n; i < dmax; i++)
                FUZZ_ASSERT(dest[i] == '\0');
        } else {
            /* truncated */
            FUZZ_ASSERT(pf_match(dest, &e, dmax - 1));
            FUZZ_ASSERT(dest[dmax - 1] == '\0');
        }
    } else {
        if (rc == PF_NOSPC)
            FUZZ_ASSERT(ret == -ESNOSPC);
        else if (rc == PF_ANYERR)
            FUZZ_ASSERT(ret < 0);
        else
            FUZZ_ASSERT(ret == rc);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < dmax; i++)
            FUZZ_ASSERT(dest[i] == '\0');
#else
        FUZZ_ASSERT(dest[0] == '\0');
#endif
    }
    free(e.s);
}

/* the start of the output in the capture file */
static off_t pf_start;

/* the capture file of the stream functions: a tmpfile, or stdout
   redirected to it. Emptied when it grows above 1MB. */
static inline FILE *pf_stream(int use_stdout) {
    static FILE *tmp;
    FILE *f;
    if (!tmp) {
        tmp = tmpfile();
        if (!tmp)
            abort();
        if (use_stdout) {
            fflush(stdout);
            if (dup2(fileno(tmp), STDOUT_FILENO) < 0)
                abort();
        }
    }
    f = use_stdout ? stdout : tmp;
    fflush(f);
    clearerr(f);
    pf_start = lseek(fileno(f), 0, SEEK_CUR);
    if (pf_start > (1 << 20)) {
        if (ftruncate(fileno(f), 0))
            abort();
        rewind(f);
        pf_start = 0;
    }
    return f;
}

/* the bytes written to f since pf_stream() into m */
static inline void pf_captured(FILE *f, pf_buf *m) {
    off_t end;
    size_t n;
    fflush(f);
    end = lseek(fileno(f), 0, SEEK_CUR);
    if (end < pf_start)
        abort();
    n = (size_t)(end - pf_start);
    m->n = 0;
    if (pread(fileno(f), pf_buf_reserve(m, n), n, pf_start) != (ssize_t)n)
        abort();
    m->n = n;
}

/* Checks the result and output of the narrow stream functions. nullarg:
   the stream or fmt was NULL. */
static inline void pf_check_stream(const pf_gen *g, int model, FILE *f,
                                   int nullarg, int ret) {
    pf_buf e = {NULL, 0, 0}, m = {NULL, 0, 0};
    int rc;
    pf_captured(f, &m);
    pf_dump(g, ret, m.s, m.n, 0);
    if (nullarg) {
        FUZZ_ASSERT(ret == -ESNULLP);
        FUZZ_ASSERT(m.n == 0);
    } else if (g->has_n) {
        FUZZ_ASSERT(ret == -EINVAL);
        FUZZ_ASSERT(m.n == 0);
    } else {
        rc = pf_expect(g, model, (size_t)-1, &e);
        if (pf_debug()) {
            fprintf(stderr, "expect rc %d ", rc);
            pf_dump_bytes("e", e.s, e.n);
            pf_dump_bytes("out", m.s, m.n);
        }
        if (rc == 0) {
            FUZZ_ASSERT(ret == (int)e.n);
            FUZZ_ASSERT(m.n == e.n && pf_match(m.s, &e, e.n));
        } else if (model == PF_SAFEC && rc != PF_ANYERR) {
            /* stops at the failing conversion */
            FUZZ_ASSERT(ret == rc);
            FUZZ_ASSERT(m.n == e.n && pf_match(m.s, &e, e.n));
        } else {
            FUZZ_ASSERT(ret < 0);
        }
    }
    free(e.s);
    free(m.s);
}

#ifndef SAFECLIB_DISABLE_WCHAR
/* Checks the result of the wide string printf functions: truncating with
   ret = the full length (snwprintf_s), or failing with ESNOSPC
   (swprintf_s, which may fail with -1 when it does not even fit into its
   temporary buffer of tmpmax wide chars). */
static inline void pf_check_wstr(const pf_gen *g, int truncating, size_t tmpmax,
                                 const wchar_t *dest, const wchar_t *fmt,
                                 rsize_t dmax, const wchar_t *buf,
                                 const wchar_t *orig, size_t dsz, int ret) {
    const size_t bsz = dsz * sizeof(wchar_t);
    pf_wbuf e = {NULL, 0, 0};
    size_t i;
    int rc;
    if (!dest) {
        FUZZ_ASSERT(ret == -ESNULLP);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, bsz);
        return;
    }
    if (dmax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(ret == -ESLEMAX);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, bsz);
        return;
    }
    if (dmax == 0) {
        FUZZ_ASSERT(ret == -ESZEROL);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, bsz);
        return;
    }
    pf_dump(g, ret, dest, dmax, 1);
    FUZZ_ASSERT_UNCHANGED(orig, buf, dmax * sizeof(wchar_t), bsz);
    if (!fmt) {
        FUZZ_ASSERT(ret == -ESNULLP);
        return;
    }
    if (g->has_n) {
        FUZZ_ASSERT(ret == -EINVAL);
        return;
    }
    rc = pf_wexpect(g, &e);
    if (rc == 0 && e.n < dmax) {
        FUZZ_ASSERT(ret == (int)e.n);
        FUZZ_ASSERT(!wmemcmp(dest, e.s, e.n));
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = e.n; i < dmax; i++)
            FUZZ_ASSERT(dest[i] == L'\0');
#else
        FUZZ_ASSERT(dest[e.n] == L'\0');
#endif
    } else if (rc == 0 && truncating) {
        FUZZ_ASSERT(ret == (int)e.n);
        FUZZ_ASSERT(!wmemcmp(dest, e.s, dmax - 1));
        FUZZ_ASSERT(dest[dmax - 1] == L'\0');
    } else {
        if (rc == 0)
            FUZZ_ASSERT(ret == -ESNOSPC || (ret == -1 && e.n >= tmpmax));
        else
            FUZZ_ASSERT(ret < 0);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < dmax; i++)
            FUZZ_ASSERT(dest[i] == L'\0');
#else
        FUZZ_ASSERT(dest[0] == L'\0');
#endif
    }
    free(e.s);
}

/* Checks the result and output of the wide stream functions (libc). */
static inline void pf_check_wstream(const pf_gen *g, FILE *f, int nullarg,
                                    int ret) {
    pf_wbuf e = {NULL, 0, 0};
    pf_buf x = {NULL, 0, 0}, m = {NULL, 0, 0};
    pf_captured(f, &m);
    pf_dump(g, ret, m.s, m.n, 1);
    if (nullarg) {
        FUZZ_ASSERT(ret == -ESNULLP);
        FUZZ_ASSERT(m.n == 0);
    } else if (g->has_n) {
        FUZZ_ASSERT(ret == -EINVAL);
        FUZZ_ASSERT(m.n == 0);
    } else if (pf_wexpect(g, &e) != 0) {
        FUZZ_ASSERT(ret < 0);
    } else if (pf_wcs2mbs(&e, &x) == 0) {
        FUZZ_ASSERT(ret == (int)e.n);
        FUZZ_ASSERT(m.n == x.n && (!x.n || !memcmp(m.s, x.s, x.n)));
    }
    /* else unconvertible to the locale: glibc returns success and drops
       the buffered output, or fails */
    free(e.s);
    free(x.s);
    free(m.s);
}
#endif /* SAFECLIB_DISABLE_WCHAR */

#endif /* FUZZ_PRINTF_H */
