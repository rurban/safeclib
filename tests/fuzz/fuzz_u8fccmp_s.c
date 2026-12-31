/* libFuzzer harness for u8fccmp_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"
#include <ctype.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    int invalid_ok = fuzz_bool(&in);
    /* dest is read up to the NUL or dmax bytes: unterminated is fine */
    char8_t *dest = fuzz_u8text(&in, dsz, fuzz_bool(&in), invalid_ok);
    /* src is a string: ssz 0 is "" */
    char8_t *src = fuzz_u8text(&in, ssz ? ssz : 1, 1, invalid_ok);
    char8_t *orig;
    size_t slen = strlen((const char *)src);
    int result = 7, result2 = 7;
    errno_t rc;

    fuzz_init();
    /* a common prefix mostly */
    if (fuzz_bool(&in) && dsz) {
        size_t n = fuzz_index(&in, (ssz < dsz ? ssz : dsz) + 1);
        memcpy(dest, src, n);
    }
    orig = (char8_t *)fuzz_dup(dest, dsz);
    {
        const char8_t *dp = mode == 0 ? NULL : dest;
        const char8_t *sp = mode == 1 ? NULL : src;
        int *rp = mode == 2 ? NULL : &result;
        rc = u8fccmp_s(dp, dmax, sp, rp);
    }

    FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    if (mode <= 2) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(mode == 2 || result == 0);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(result == 0);
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(result == 0);
    } else if (!u8a_valid(dest, dmax) || !u8a_valid(src, slen)) {
        FUZZ_ASSERT(rc == EILSEQ);
        FUZZ_ASSERT(result == 0);
    } else {
        /* dest ends at the NUL or dmax */
        char8_t *d = u8a_cstr(dest, dmax);
        size_t dlen = strlen((const char *)d), i;
        rsize_t fmax = dlen * 3 + 1, flen;
        char8_t *fc = (char8_t *)malloc(fmax);
        if (!fc)
            abort();
        FUZZ_ASSERT(rc == EOK);
        if (u8a_ascii(d, dlen) && u8a_ascii(src, slen)) {
            /* the ASCII model */
            int c = 0;
            for (i = 0; !c; i++) {
                c = tolower(d[i]) - tolower(src[i]);
                if (!d[i])
                    break;
            }
            FUZZ_ASSERT(result == u8a_sign(c));
        }
        /* reflexive */
        FUZZ_ASSERT(u8fccmp_s(dest, dmax, d, &result2) == EOK);
        FUZZ_ASSERT(result2 == 0);
        /* antisymmetric */
        FUZZ_ASSERT(u8fccmp_s(src, slen + 1, d, &result2) == EOK);
        FUZZ_ASSERT(result2 == -result);
        /* caseless: equal to the ASCII case-swapped dest */
        for (i = 0; i < dlen; i++)
            if (isalpha(d[i]))
                d[i] = (char8_t)(d[i] ^ 0x20);
        FUZZ_ASSERT(u8fccmp_s(dest, dmax, d, &result2) == EOK);
        FUZZ_ASSERT(result2 == 0);
        /* and to its full case-folding. Not with U+0345, a combining mark
           folding to the starter U+03B9, where the folding changes the
           canonical composition: U+0345 U+0301 is not canonical caseless
           equal to U+03B9 U+0301 (Unicode D145) */
        if (!strstr((const char *)d, "\xcd\x85")) {
            FUZZ_ASSERT(u8fc_s(fc, fmax, d, &flen) == EOK);
            FUZZ_ASSERT(u8fccmp_s(dest, dmax, fc, &result2) == EOK);
            FUZZ_ASSERT(result2 == 0);
        }
        free(fc);
        free(d);
    }

    free(orig);
    free(src);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
