/* libFuzzer harness for memccpy_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_memlib.h"

#ifndef SAFECLIB_DISABLE_EXTENSIONS
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 8);
    size_t dn = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t sn = mode == 0 ? 0 : fuzz_size(&in, FUZZ_MAX_SIZE);
    uint8_t *dbuf = fuzz_mem(&in, dn);
    uint8_t *sbuf = fuzz_mem(&in, sn);
    uint8_t *dexp = (uint8_t *)fuzz_dup(dbuf, dn);
    uint8_t *sexp = (uint8_t *)fuzz_dup(sbuf, sn);
    uint8_t *dest = dbuf, *edest = dexp;
    const uint8_t *src = sbuf, *esrc = sexp;
    size_t doff = 0, soff = 0, i;
    rsize_t dmax, n;
    /* mostly a byte, else any int, converted to unsigned char */
    int c = fuzz_bool(&in) ? fuzz_u8(&in) : (int)fuzz_u32(&in);
    errno_t rc, exp;
    int overlap = 0;

    fuzz_init();
    if (mode == 0) {
        /* dest and src in one buffer */
        doff = fuzz_index(&in, dn + 1);
        soff = fuzz_index(&in, dn + 1);
        dest = dbuf + doff;
        edest = dexp + doff;
        src = dbuf + soff;
        esrc = dexp + soff;
        dmax = fuzz_dmax(&in, dn - doff, RSIZE_MAX_MEM);
        n = fuzz_mem_count(&in, dn - soff, RSIZE_MAX_MEM);
        /* here dest == src is an overlap too */
        overlap = doff < soff + n && soff < doff + dmax;
    } else {
        dmax = fuzz_dmax(&in, dn, RSIZE_MAX_MEM);
        n = fuzz_mem_count(&in, sn, RSIZE_MAX_MEM);
        if (mode == 1)
            dest = NULL;
        else if (mode == 2)
            src = NULL;
    }

    if (!dest)
        exp = ESNULLP;
    else if (dmax == 0)
        exp = ESZEROL;
    else if (dmax > RSIZE_MAX_MEM)
        exp = ESLEMAX;
    else if (n == 0) {
        exp = EOK;
        edest[0] = '\0';
    } else {
        if (!src)
            exp = ESNULLP;
        else if (n > dmax)
            exp = n > RSIZE_MAX_MEM ? ESLEMAX : ESNOSPC;
        else if (overlap)
            exp = ESOVRLP;
        else {
            for (i = 0; i < n && esrc[i] != (uint8_t)c; i++)
                ;
            if (i < n) {
                /* found: copied with c, the rest up to n cleared */
                memcpy(edest, esrc, i + 1);
#ifdef SAFECLIB_STR_NULL_SLACK
                memset(edest + i + 1, 0, n - i - 1);
#endif
                exp = EOK;
            } else if (n < dmax) {
                /* truncated: n bytes copied and terminated */
                memcpy(edest, esrc, n);
                edest[n] = '\0';
                exp = EOK;
            } else {
                exp = ESNOSPC;
            }
        }
        if (exp != EOK)
            memset(edest, 0, dmax);
    }

    rc = memccpy_s(dest, dmax, src, c, n);

    FUZZ_ASSERT(rc == exp);
    FUZZ_ASSERT(!memcmp(dbuf, dexp, dn));
    FUZZ_ASSERT(!memcmp(sbuf, sexp, sn));

    free(sexp);
    free(dexp);
    free(sbuf);
    free(dbuf);
    return 0;
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
