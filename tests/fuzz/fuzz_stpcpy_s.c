/* libFuzzer harness for stpcpy_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 10);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = fuzz_str(&in, ssz, fuzz_bool(&in));
    char *orig;
    char *dest = buf;
    const char *src = sbuf;
    char *ret;
    errno_t err = -1;
    errno_t *errp = &err;
    size_t off, len;

    fuzz_init();
    /* src is a string: terminated, or at least dmax long */
    if (ssz && strnlen(sbuf, ssz) == ssz && ssz < dmax)
        sbuf[ssz - 1] = '\0';
    if (!ssz)
        src = "";
    switch (mode) {
    case 0: /* src inside dest */
        if (!dsz)
            break;
        buf[dsz - 1] = '\0';
        src = buf + fuzz_index(&in, dsz);
        break;
    case 1: /* dest inside src, dest[dmax] stays within sbuf */
        if (!ssz)
            break;
        sbuf[ssz - 1] = '\0';
        off = fuzz_index(&in, ssz);
        dest = sbuf + off;
        if (dmax <= RSIZE_MAX_STR && dmax > ssz - off)
            dmax = ssz - off;
        break;
    case 2:
        dest = NULL;
        break;
    case 3:
        src = NULL;
        break;
    case 4:
        errp = NULL;
        break;
    case 5: /* the same string, walks to its end */
        src = dest;
        break;
    default:
        break;
    }
    orig = fuzz_dup(buf, dsz);

    ret = stpcpy_s(dest, dmax, src, errp);

    if (mode <= 1) {
        /* overlapping: only the memory safety and the rc set are checked */
        FUZZ_ASSERT(err == EOK || err == ESOVRLP || err == ESNOSPC ||
                    err == ESZEROL || err == ESLEMAX);
        if (err == EOK)
            FUZZ_ASSERT(ret >= dest && ret < dest + dmax && *ret == '\0');
        else
            FUZZ_ASSERT(ret == NULL);
    } else if (!errp) {
        FUZZ_ASSERT(ret == NULL);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    } else if (!dest) {
        FUZZ_ASSERT(err == ESNULLP && ret == NULL);
    } else if (dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(err == (dmax ? ESLEMAX : ESZEROL) && ret == NULL);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (!src) {
        FUZZ_ASSERT(err == ESNULLP && ret == NULL);
        FUZZ_ASSERT(dest[0] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (off = 0; off < dmax; off++)
            FUZZ_ASSERT(dest[off] == '\0');
#endif
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    } else {
        if (src == dest)
            len = strnlen(orig, dmax);
        else
            len = strnlen(src, ssz < dmax ? ssz : dmax);
        if (len < dmax) {
            FUZZ_ASSERT(err == EOK);
            FUZZ_ASSERT(ret == dest + len);
            if (src == dest)
                FUZZ_ASSERT(!memcmp(dest, orig, len));
            else
                FUZZ_ASSERT(!memcmp(dest, src, len));
            FUZZ_ASSERT(dest[len] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
            for (off = len; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
#endif
        } else {
            /* src does not fit, or is unterminated within ssz >= dmax */
            FUZZ_ASSERT(err == ESNOSPC && ret == NULL);
            FUZZ_ASSERT(dest[0] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
            for (off = 0; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
#endif
        }
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    }

    free(orig);
    free(sbuf);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
