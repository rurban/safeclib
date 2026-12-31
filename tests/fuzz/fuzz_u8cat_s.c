/* libFuzzer harness for u8cat_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    int invalid_ok = fuzz_bool(&in);
    char8_t *buf = fuzz_u8text(&in, dsz, fuzz_bool(&in), 1);
    /* src is a string: ssz 0 is "" */
    char8_t *sbuf = fuzz_u8text(&in, ssz ? ssz : 1, 1, invalid_ok);
    char8_t *orig;
    char8_t *dest = buf;
    const char8_t *src = sbuf;
    size_t off;
    int overlap = 0;
    errno_t rc;

    fuzz_init();
    /* a short dest string mostly, to leave room for src */
    if (dsz && fuzz_bool(&in))
        buf[fuzz_index(&in, dsz)] = '\0';
    orig = (char8_t *)fuzz_dup(buf, dsz);
    switch (mode) {
    case 0: /* src inside dest */
        if (!dsz)
            break;
        off = fuzz_index(&in, dsz);
        buf[dsz - 1] = '\0';
        src = buf + off;
        overlap = 1;
        break;
    case 1: /* dest inside src, dest[dmax] stays within sbuf */
        if (!ssz)
            break;
        off = fuzz_index(&in, ssz);
        dest = sbuf + off;
        if (dmax <= RSIZE_MAX_STR && dmax > ssz - off)
            dmax = ssz - off;
        overlap = 1;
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

    rc = u8cat_s(dest, dmax, src);

    if (overlap) {
        FUZZ_ASSERT(rc == EOK || rc == ESOVRLP || rc == ESNOSPC ||
                    rc == ESUNTERM || rc == ESZEROL || rc == ESLEMAX ||
                    rc == EILSEQ);
    } else if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (!src) {
        FUZZ_ASSERT(rc == ESNULLP);
        for (off = 0; off < dmax; off++)
            FUZZ_ASSERT(dest[off] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    } else {
        /* model: walk the sequences of src from the end of dest until the
           NUL or dmax */
        size_t dlen = strnlen((const char *)orig, dmax);
        size_t p = 0;
        errno_t expect;
        for (;;) {
            int len;
            if (dlen == dmax) {
                expect = ESUNTERM;
                break;
            }
            if (dlen + p >= dmax) {
                expect = ESNOSPC;
                break;
            }
            if (!src[p]) {
                expect = EOK;
                break;
            }
            len = u8a_seqlen(src + p, strlen((const char *)src + p));
            if (!len) {
                expect = EILSEQ;
                break;
            }
            p += (size_t)len;
        }
        FUZZ_ASSERT(rc == expect);
        if (rc == EOK) {
            FUZZ_ASSERT(!memcmp(dest, orig, dlen));
            FUZZ_ASSERT(!memcmp(dest + dlen, src, p + 1));
            for (off = dlen + p; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
        } else {
            for (off = 0; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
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
