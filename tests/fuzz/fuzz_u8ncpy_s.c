/* libFuzzer harness for u8ncpy_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    /* src is read up to the NUL or slen bytes: unterminated is fine */
    rsize_t slen = fuzz_dmax(&in, ssz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    int invalid_ok = fuzz_bool(&in);
    char8_t *buf = fuzz_u8text(&in, dsz, fuzz_bool(&in), 1);
    char8_t *sbuf = fuzz_u8text(&in, ssz, fuzz_bool(&in), invalid_ok);
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    char8_t *dest = buf;
    const char8_t *src = sbuf;
    char8_t *joint = NULL;
    size_t off;
    int overlap = 0;
    errno_t rc;

    fuzz_init();
    switch (mode) {
    case 0: /* src inside dest */
        if (!dsz)
            break;
        off = fuzz_index(&in, dsz);
        src = buf + off;
        if (slen <= RSIZE_MAX_STR && slen > dsz - off)
            slen = dsz - off;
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
    case 4: /* src directly followed by dest: adjacent, not overlapping */
        joint = (char8_t *)malloc(ssz + dsz);
        if (!joint)
            abort();
        memcpy(joint, sbuf, ssz);
        memcpy(joint + ssz, buf, dsz);
        src = joint;
        dest = joint + ssz;
        break;
    default:
        break;
    }

    rc = u8ncpy_s(dest, dmax, src, slen);

    if (overlap) {
        FUZZ_ASSERT(rc == EOK || rc == ESOVRLP || rc == ESNOSPC ||
                    rc == ESZEROL || rc == ESLEMAX || rc == EILSEQ);
    } else if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (slen == 0) {
        /* src is not checked then */
        FUZZ_ASSERT(rc == EOK);
        for (off = 0; off < dmax; off++)
            FUZZ_ASSERT(dest[off] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    } else if (!src) {
        FUZZ_ASSERT(rc == ESNULLP);
        for (off = 0; off < dmax; off++)
            FUZZ_ASSERT(dest[off] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    } else if (slen > RSIZE_MAX_STR) {
        /* dest is cleared up to its old length */
        size_t dlen = strnlen((const char *)orig, dmax);
        FUZZ_ASSERT(rc == ESLEMAX);
        for (off = 0; off < dlen; off++)
            FUZZ_ASSERT(dest[off] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, dest, dlen, dsz);
    } else {
        /* model: walk the sequences of src until the NUL, slen or dmax.
           A character cut by slen is not copied. */
        size_t p = 0;
        errno_t expect;
        for (;;) {
            int len;
            if (p >= dmax) {
                expect = ESNOSPC;
                break;
            }
            if (p >= slen || !src[p]) {
                expect = EOK;
                break;
            }
            len = u8a_seqlen(src + p, slen - p);
            if (!len) {
                int decl = u8a_decl(src[p]);
                expect = decl && (size_t)decl > slen - p ? EOK : EILSEQ;
                break;
            }
            p += (size_t)len;
        }
        FUZZ_ASSERT(rc == expect);
        if (rc == EOK) {
            FUZZ_ASSERT(!memcmp(dest, src, p));
            for (off = p; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
        } else {
            for (off = 0; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
        }
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    }

    free(joint);
    free(orig);
    free(sbuf);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
