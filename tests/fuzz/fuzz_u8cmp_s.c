/* libFuzzer harness for u8cmp_s, see fuzz.h.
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
        rc = u8cmp_s(dp, dmax, sp, rp);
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
        size_t dlen = strlen((const char *)d);
        rsize_t nmax = dlen * 4 + 16, nlen;
        char8_t *nfd = (char8_t *)malloc(nmax);
        if (!nfd)
            abort();
        FUZZ_ASSERT(rc == EOK);
        if (u8a_ascii(d, dlen) && u8a_ascii(src, slen))
            FUZZ_ASSERT(u8a_sign(result) ==
                        u8a_sign(strcmp((const char *)d, (const char *)src)));
        /* reflexive */
        FUZZ_ASSERT(u8cmp_s(dest, dmax, d, &result2) == EOK);
        FUZZ_ASSERT(result2 == 0);
        /* antisymmetric */
        FUZZ_ASSERT(u8cmp_s(src, slen + 1, d, &result2) == EOK);
        FUZZ_ASSERT(u8a_sign(result2) == -u8a_sign(result));
        /* canonically equivalent to its decomposition */
        FUZZ_ASSERT(u8norm_s(nfd, nmax, d, WCSNORM_NFD, &nlen) == EOK);
        FUZZ_ASSERT(u8cmp_s(dest, dmax, nfd, &result2) == EOK);
        FUZZ_ASSERT(result2 == 0);
        free(nfd);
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
