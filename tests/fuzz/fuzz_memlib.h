/* Shared libFuzzer bodies for the mem*_s harnesses, see fuzz.h.
 *
 * The 8, 16 and 32 bit variants differ only in the element size es: dmax
 * is in bytes (dlen of memcmp16/32_s in elements), the counts slen, n and
 * len in elements. The expected result is computed on copies of all
 * buffers, which must equal the buffers after the call, so nothing outside
 * of the documented range may be written.
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef FUZZ_MEMLIB_H
#define FUZZ_MEMLIB_H

#include "fuzz.h"

/* An element count for a buffer of n elements: mostly <= n, else 0, just
   above rmax or SIZE_MAX (where count * es wraps), which must be rejected
   before any access. */
static inline rsize_t fuzz_mem_count(fuzz_in *in, size_t n, rsize_t rmax) {
    switch (fuzz_op(in, 8)) {
    case 0:
        return 0;
    case 1:
        return rmax + 1;
    case 2:
        return (rsize_t)-1;
    default:
        return fuzz_index(in, n + 1);
    }
}

/* store the element value v of es bytes at p */
static inline void fuzz_mem_put(uint8_t *p, size_t es, uint32_t v) {
    if (es == 1) {
        *p = (uint8_t)v;
    } else if (es == 2) {
        uint16_t v16 = (uint16_t)v;
        memcpy(p, &v16, 2);
    } else {
        memcpy(p, &v, 4);
    }
}

/* the element of es bytes at p */
static inline uint32_t fuzz_mem_get(const uint8_t *p, size_t es) {
    if (es == 1) {
        return *p;
    } else if (es == 2) {
        uint16_t v16;
        memcpy(&v16, p, 2);
        return v16;
    } else {
        uint32_t v;
        memcpy(&v, p, 4);
        return v;
    }
}

typedef errno_t (*fuzz_copy_fn)(void *dest, rsize_t dmax, const void *src,
                                rsize_t slen);

/* memcpy*_s and memmove*_s: copy slen elements. With ovrlp, overlapping
   dest[0, dmax/es) and src[0, slen) elements are rejected with ESOVRLP,
   dest == src is allowed. On errors after a valid dest and dmax, dest is
   cleared up to dmax. */
static inline int fuzz_mem_copy(const uint8_t *data, size_t size, size_t es,
                                int ovrlp, fuzz_copy_fn fn) {
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 8);
    size_t dn = fuzz_size(&in, FUZZ_MAX_SIZE / es);
    size_t sn = mode <= 1 ? 0 : fuzz_size(&in, FUZZ_MAX_SIZE / es);
    uint8_t *dbuf = fuzz_mem(&in, dn * es);
    uint8_t *sbuf = fuzz_mem(&in, sn * es);
    uint8_t *dexp = (uint8_t *)fuzz_dup(dbuf, dn * es);
    uint8_t *sexp = (uint8_t *)fuzz_dup(sbuf, sn * es);
    size_t doff = 0, soff = 0;
    uint8_t *dest = dbuf, *edest = dexp;
    const uint8_t *src = sbuf, *esrc = sexp;
    rsize_t dmax, slen;
    errno_t rc, exp;
    int overlap = 0;

    fuzz_init();
    if (mode <= 1) {
        /* dest and src in one buffer, mode 1: at the same address */
        doff = fuzz_index(&in, dn + 1);
        soff = mode ? doff : fuzz_index(&in, dn + 1);
        dest = dbuf + doff * es;
        edest = dexp + doff * es;
        src = dbuf + soff * es;
        esrc = dexp + soff * es;
        dmax = fuzz_dmax(&in, (dn - doff) * es, RSIZE_MAX_MEM);
        slen = fuzz_mem_count(&in, dn - soff, RSIZE_MAX_MEM / es);
        if (dmax <= RSIZE_MAX_MEM && slen <= dmax / es)
            overlap =
                doff != soff && doff < soff + slen && soff < doff + dmax / es;
    } else {
        dmax = fuzz_dmax(&in, dn * es, RSIZE_MAX_MEM);
        slen = fuzz_mem_count(&in, sn, RSIZE_MAX_MEM / es);
        if (mode == 2)
            dest = NULL;
        else if (mode == 3)
            src = NULL;
    }

    if (slen == 0)
        exp = EOK;
    else if (!dest)
        exp = ESNULLP;
    else if (dmax == 0)
        exp = ESZEROL;
    else if (dmax > RSIZE_MAX_MEM)
        exp = ESLEMAX;
    else {
        if (!src)
            exp = ESNULLP;
        else if (slen > dmax / es)
            exp = slen > RSIZE_MAX_MEM / es ? ESLEMAX : ESNOSPC;
        else if (ovrlp && overlap)
            exp = ESOVRLP;
        else
            exp = EOK;
        if (exp == EOK)
            memmove(edest, esrc, slen * es);
        else
            memset(edest, 0, dmax);
    }

    rc = fn(dest, dmax, src, slen);

    FUZZ_ASSERT(rc == exp);
    FUZZ_ASSERT(!memcmp(dbuf, dexp, dn * es));
    FUZZ_ASSERT(!memcmp(sbuf, sexp, sn * es));

    free(sexp);
    free(dexp);
    free(sbuf);
    free(dbuf);
    return 0;
}

typedef errno_t (*fuzz_set_fn)(void *dest, rsize_t dmax, uint32_t value,
                               rsize_t n);

/* memset*_s: set n elements to value. n > dmax/es (and for memset_s a value
   > 255) sets dmax/es elements and fails. */
static inline int fuzz_mem_set(const uint8_t *data, size_t size, size_t es,
                               fuzz_set_fn fn) {
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 8);
    size_t dn = fuzz_size(&in, FUZZ_MAX_SIZE / es);
    uint8_t *buf = fuzz_mem(&in, dn * es);
    uint8_t *exp_buf = (uint8_t *)fuzz_dup(buf, dn * es);
    uint8_t *dest = mode ? buf : NULL;
    rsize_t dmax = fuzz_dmax(&in, dn * es, RSIZE_MAX_MEM);
    rsize_t n = fuzz_mem_count(&in, dn, RSIZE_MAX_MEM / es);
    /* mostly a byte, else any value, > 255 or negative for memset_s */
    uint32_t value = fuzz_bool(&in) ? fuzz_u8(&in) : fuzz_u32(&in);
    errno_t rc, exp = EOK;
    size_t i, cnt = 0;

    fuzz_init();
    if (!dest)
        exp = ESNULLP;
    else if (n == 0)
        exp = EOK;
    else if (dmax > RSIZE_MAX_MEM)
        exp = ESLEMAX;
    else if (es == 1 && (int)value > 255) {
        exp = ESLEMAX;
        cnt = dmax;
    } else if (n > dmax / es) {
        exp = n > RSIZE_MAX_MEM / es ? ESLEMAX : ESNOSPC;
        cnt = dmax / es;
    } else
        cnt = n;
    for (i = 0; i < cnt; i++)
        fuzz_mem_put(exp_buf + i * es, es, value);

    rc = fn(dest, dmax, value, n);

    FUZZ_ASSERT(rc == exp);
    FUZZ_ASSERT(!memcmp(buf, exp_buf, dn * es));

    free(exp_buf);
    free(buf);
    return 0;
}

typedef errno_t (*fuzz_zero_fn)(void *dest, rsize_t len);

/* memzero*_s: zero len elements */
static inline int fuzz_mem_zero(const uint8_t *data, size_t size, size_t es,
                                fuzz_zero_fn fn) {
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 8);
    size_t dn = fuzz_size(&in, FUZZ_MAX_SIZE / es);
    uint8_t *buf = fuzz_mem(&in, dn * es);
    uint8_t *exp_buf = (uint8_t *)fuzz_dup(buf, dn * es);
    uint8_t *dest = mode ? buf : NULL;
    rsize_t len = fuzz_mem_count(&in, dn, RSIZE_MAX_MEM / es);
    errno_t rc, exp;

    fuzz_init();
    if (!dest)
        exp = ESNULLP;
    else if (len > RSIZE_MAX_MEM / es)
        exp = ESLEMAX;
    else if (len == 0)
        exp = ESZEROL;
    else {
        exp = EOK;
        memset(exp_buf, 0, len * es);
    }

    rc = fn(dest, len);

    FUZZ_ASSERT(rc == exp);
    FUZZ_ASSERT(!memcmp(buf, exp_buf, dn * es));

    free(exp_buf);
    free(buf);
    return 0;
}

typedef errno_t (*fuzz_cmp_fn)(const void *dest, rsize_t dlen, const void *src,
                               rsize_t slen, int *diff);

/* memcmp*_s: compare the first slen elements, dlen and slen in elements.
   diff is the sign of the first difference, or with sub its difference.
   On errors after a valid diff, *diff is -1. */
static inline int fuzz_mem_cmp(const uint8_t *data, size_t size, size_t es,
                               int sub, fuzz_cmp_fn fn) {
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 8);
    size_t dn = fuzz_size(&in, FUZZ_MAX_SIZE / es);
    size_t sn = fuzz_size(&in, FUZZ_MAX_SIZE / es);
    uint8_t *dbuf = fuzz_mem(&in, dn * es);
    uint8_t *sbuf = fuzz_mem(&in, sn * es);
    uint8_t *dorig, *sorig;
    size_t smax = sn; /* elements readable at src */
    const uint8_t *dest = dbuf, *src = sbuf;
    rsize_t dlen = fuzz_mem_count(&in, dn, RSIZE_MAX_MEM / es);
    rsize_t slen;
    int diff = 12345, expdiff = -1;
    int *diffp = &diff;
    errno_t rc, exp;
    size_t i, off;

    fuzz_init();
    /* often a prefix of dest, maybe with one byte changed, so that equal
       ranges are likely */
    if (fuzz_bool(&in)) {
        size_t m = sn < dn ? sn : dn;
        memcpy(sbuf, dbuf, m * es);
        if (m && fuzz_bool(&in))
            sbuf[fuzz_index(&in, m * es)] ^= (uint8_t)(1 + fuzz_u8(&in) % 255);
    }
    dorig = (uint8_t *)fuzz_dup(dbuf, dn * es);
    sorig = (uint8_t *)fuzz_dup(sbuf, sn * es);
    switch (mode) {
    case 0:
        diffp = NULL;
        break;
    case 1:
        dest = NULL;
        break;
    case 2:
        src = NULL;
        break;
    case 3: /* src inside dest, or the same */
        off = fuzz_index(&in, dn + 1);
        src = dbuf + off * es;
        smax = dn - off;
        break;
    default:
        break;
    }
    slen = fuzz_mem_count(&in, smax, RSIZE_MAX_MEM / es);

    if (!diffp)
        exp = ESNULLP;
    else if (!dest || !src)
        exp = ESNULLP;
    else if (dlen == 0)
        exp = ESZEROL;
    else if (dlen > RSIZE_MAX_MEM / es)
        exp = ESLEMAX;
    else if (slen == 0)
        exp = ESZEROL;
    else if (slen > RSIZE_MAX_MEM / es)
        exp = ESLEMAX;
    else if (slen > dlen)
        exp = ESNOSPC;
    else {
        exp = EOK;
        expdiff = 0;
        for (i = 0; i < slen; i++) {
            uint32_t d = fuzz_mem_get(dest + i * es, es);
            uint32_t s = fuzz_mem_get(src + i * es, es);
            if (d != s) {
                expdiff = sub ? (int)d - (int)s : d < s ? -1 : 1;
                break;
            }
        }
    }

    rc = fn(dest, dlen, src, slen, diffp);

    FUZZ_ASSERT(rc == exp);
    if (diffp)
        FUZZ_ASSERT(diff == expdiff);
    else
        FUZZ_ASSERT(diff == 12345);
    FUZZ_ASSERT(!memcmp(dbuf, dorig, dn * es));
    FUZZ_ASSERT(!memcmp(sbuf, sorig, sn * es));

    free(sorig);
    free(dorig);
    free(sbuf);
    free(dbuf);
    return 0;
}

typedef errno_t (*fuzz_chr_fn)(const void *dest, rsize_t dmax, int ch,
                               void **resultp);

/* memchr_s, with rev memrchr_s: the first or last ch in dest[0, dmax) */
static inline int fuzz_mem_chr(const uint8_t *data, size_t size, int rev,
                               fuzz_chr_fn fn) {
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 8);
    size_t dn = fuzz_size(&in, FUZZ_MAX_SIZE);
    uint8_t *buf = fuzz_mem(&in, dn);
    uint8_t *orig = (uint8_t *)fuzz_dup(buf, dn);
    rsize_t dmax = fuzz_dmax(&in, dn, RSIZE_MAX_MEM);
    /* mostly a byte, else any int: > 255 must fail, negative ones are
       converted to unsigned char */
    int ch = fuzz_op(&in, 4) ? fuzz_u8(&in) : (int)fuzz_u32(&in);
    const uint8_t *dest = mode == 1 ? NULL : buf;
    void *result = (void *)&in, *expres = NULL;
    void **resultp = mode == 0 ? NULL : &result;
    errno_t rc, exp;
    size_t i;

    fuzz_init();
    if (!resultp || !dest)
        exp = ESNULLP;
    else if (dmax == 0)
        exp = ESZEROL;
    else if (dmax > RSIZE_MAX_MEM || ch > 255)
        exp = ESLEMAX;
    else {
        for (i = 0; i < dmax; i++) {
            if (dest[i] == (uint8_t)ch) {
                expres = (void *)&buf[i];
                if (!rev)
                    break;
            }
        }
        exp = expres ? EOK : ESNOTFND;
    }

    rc = fn(dest, dmax, ch, resultp);

    FUZZ_ASSERT(rc == exp);
    if (resultp)
        FUZZ_ASSERT(result == expres);
    else
        FUZZ_ASSERT(result == (void *)&in);
    FUZZ_ASSERT(!memcmp(buf, orig, dn));

    free(orig);
    free(buf);
    return 0;
}

#endif /* FUZZ_MEMLIB_H */
