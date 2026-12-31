/* libFuzzer harness for strncpy_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    rsize_t slen = fuzz_dmax(&in, ssz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = fuzz_str(&in, ssz, fuzz_bool(&in));
    char *orig;
    char *dest = buf;
    const char *src = sbuf;
    size_t off;
    errno_t rc;

    fuzz_init();
    /* slen beyond the size of src only for a terminated src */
    if (ssz && slen <= RSIZE_MAX_STR && fuzz_bool(&in)) {
        sbuf[ssz - 1] = '\0';
        slen += fuzz_size(&in, FUZZ_MAX_SIZE);
    }
    switch (mode) {
    case 0: /* src inside dest */
        if (!dsz)
            break;
        off = fuzz_index(&in, dsz);
        buf[dsz - 1] = '\0';
        src = buf + off;
        if (slen <= RSIZE_MAX_STR && slen > dsz - off)
            slen = dsz - off;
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
    default:
        break;
    }
    orig = fuzz_dup(buf, dsz);

    rc = strncpy_s(dest, dmax, src, slen);

    if (mode <= 1 && (dsz || mode == 1) && (ssz || mode == 0)) {
        /* overlapping: only the memory safety and the rc set are checked */
        FUZZ_ASSERT(rc == EOK || rc == ESOVRLP || rc == ESNOSPC ||
                    rc == ESZEROL || rc == ESLEMAX);
    } else if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (slen == 0) {
        /* src is not checked */
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(dest[0] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (off = 0; off < dmax; off++)
            FUZZ_ASSERT(dest[off] == '\0');
#endif
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    } else if (!src) {
        FUZZ_ASSERT(rc == ESNULLP);
        for (off = 0; off < dmax; off++)
            FUZZ_ASSERT(dest[off] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    } else if (slen > RSIZE_MAX_STR) {
        /* clears the dest string */
        size_t dlen = strnlen(orig, dmax);
        FUZZ_ASSERT(rc == ESLEMAX);
        for (off = 0; off < dlen; off++)
            FUZZ_ASSERT(dest[off] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, dest, dlen, dsz);
    } else {
        /* at most slen chars of src, which is readable up to slen or
           terminated */
        size_t n = strnlen(src, slen < ssz ? slen : ssz);
        if (n < dmax) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(!memcmp(dest, src, n));
            FUZZ_ASSERT(dest[n] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
            for (off = n; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
#endif
        } else {
            FUZZ_ASSERT(rc == ESNOSPC);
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
    return 0;
}
