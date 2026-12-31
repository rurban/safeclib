/* libFuzzer harness for u8fc_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"
#include <ctype.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE * 2);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    int with_len = fuzz_bool(&in);
    char8_t *buf = fuzz_u8text(&in, dsz, 0, 1);
    /* src is a string: ssz 0 is "" */
    char8_t *src = fuzz_u8text(&in, ssz ? ssz : 1, 1, fuzz_bool(&in));
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    char8_t *dest = mode == 0 ? NULL : buf;
    const char8_t *sp = mode == 1 ? NULL : src;
    rsize_t len = 7, *lenp = with_len ? &len : NULL;
    size_t slen = strlen((const char *)src), off;
    errno_t rc;

    fuzz_init();
    rc = u8fc_s(dest, dmax, sp, lenp);

    if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!with_len || len == 0);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (!sp) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(dest[0] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, dest, 1, dsz);
    } else if (!u8a_valid(src, slen)) {
        FUZZ_ASSERT(rc == EILSEQ);
        FUZZ_ASSERT(dest[0] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    } else {
        /* 3x the byte-length is always sufficient */
        rsize_t fmax = slen * 3 + 1, flen = 0, flen2 = 0;
        char8_t *full = (char8_t *)malloc(fmax);
        char8_t *again = (char8_t *)malloc(fmax);
        if (!full || !again)
            abort();
        FUZZ_ASSERT(u8fc_s(full, fmax, src, &flen) == EOK);
        FUZZ_ASSERT(strlen((const char *)full) == flen);
        FUZZ_ASSERT(u8a_valid(full, fmax));
#ifndef SAFECLIB_DISABLE_WCHAR
        {
            /* model: towfc_s() codepoint by codepoint */
            char8_t *model = (char8_t *)malloc(slen * 12 + 1);
            size_t i = 0, mlen = 0;
            if (!model)
                abort();
            while (src[i]) {
                int n = u8a_seqlen(src + i, slen - i), k;
                uint32_t cp = u8a_decode(src + i, n);
                wchar_t fc[4];
                int fn = towfc_s(fc, 4, cp);
                if (fn <= 0) {
                    fc[0] = (wchar_t)cp;
                    fn = 1;
                }
                for (k = 0; k < fn; k++)
                    mlen += (size_t)u8a_encode((uint32_t)fc[k], model + mlen);
                i += (size_t)n;
            }
            FUZZ_ASSERT(mlen == flen);
            FUZZ_ASSERT(!memcmp(model, full, mlen));
            free(model);
        }
#endif
        if (u8a_ascii(src, slen)) {
            for (off = 0; off < slen; off++)
                FUZZ_ASSERT(full[off] == (char8_t)tolower(src[off]));
        }
        /* full case-folding is idempotent */
        FUZZ_ASSERT(u8fc_s(again, fmax, full, &flen2) == EOK);
        FUZZ_ASSERT(flen2 == flen);
        FUZZ_ASSERT(!memcmp(again, full, flen + 1));

        if (flen < dmax) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(!memcmp(dest, full, flen + 1));
            for (off = flen; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
        } else {
            FUZZ_ASSERT(rc == ESNOSPC);
            FUZZ_ASSERT(dest[0] == '\0');
        }
        /* the needed length also with ESNOSPC */
        FUZZ_ASSERT(!with_len || len == flen);
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
        free(again);
        free(full);
    }

    free(orig);
    free(src);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
