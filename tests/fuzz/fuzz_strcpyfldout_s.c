/* libFuzzer harness for strcpyfldout_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    unsigned smode = fuzz_op(&in, 8);
    rsize_t slen;
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = fuzz_str(&in, ssz, 0);
    char *orig;
    char *dest = buf;
    const char *src = sbuf;
    size_t off;
    errno_t rc;

    fuzz_init();
    /* src is a field of slen chars: slen <= ssz, unless slen > dmax is
       rejected before src is read */
    if (smode == 0)
        slen = RSIZE_MAX_STR + 1;
    else if (smode == 1 && dmax < RSIZE_MAX_STR)
        slen = dmax + 1 + fuzz_size(&in, 4);
    else
        slen = fuzz_index(&in, ssz + 1);
    switch (mode) {
    case 0: /* src inside dest */
        if (!dsz || smode <= 1)
            break;
        off = fuzz_index(&in, dsz);
        src = buf + off;
        if (slen > dsz - off)
            slen = dsz - off;
        break;
    case 1: /* dest inside src, dest[dmax] stays within sbuf */
        if (!ssz)
            break;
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

    rc = strcpyfldout_s(dest, dmax, src, slen);

    if (mode <= 1) {
        /* overlapping: only the memory safety and the rc set are checked */
        FUZZ_ASSERT(rc == EOK || rc == ESOVRLP || rc == ESNOSPC ||
                    rc == ESZEROL || rc == ESLEMAX);
    } else if (slen == 0) {
        /* allowed since C11, a no-op */
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    } else if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (dmax ? ESLEMAX : ESZEROL));
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (!src) {
        FUZZ_ASSERT(rc == ESNULLP);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (off = 0; off < dmax; off++)
            FUZZ_ASSERT(dest[off] == '\0');
#endif
        FUZZ_ASSERT(dest[0] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    } else if (slen > dmax) {
        /* dest is nulled up to its old string length */
        size_t len = strnlen(orig, dmax);
        FUZZ_ASSERT(rc == (slen > RSIZE_MAX_STR ? ESLEMAX : ESNOSPC));
        FUZZ_ASSERT(dest[0] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (off = 0; off < len; off++)
            FUZZ_ASSERT(dest[off] == '\0');
#else
        len = 1;
#endif
        FUZZ_ASSERT_UNCHANGED(orig, dest, len, dsz);
    } else {
        /* slen chars copied, NULs included, truncated to dmax - 1 and
           terminated, the rest nulled */
        size_t len = slen < dmax ? slen : dmax - 1;
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(!memcmp(dest, src, len));
        for (off = len; off < dmax; off++)
            FUZZ_ASSERT(dest[off] == '\0');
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
