/* libFuzzer harness for u8icmp_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    /* dest is read up to the NUL or dmax bytes: unterminated is fine */
    char8_t *dest = fuzz_u8text(&in, dsz, fuzz_bool(&in), 1);
    /* src is a string: ssz 0 is "" */
    char8_t *src = fuzz_u8text(&in, ssz ? ssz : 1, 1, 1);
    char8_t *orig;
    int result = 7;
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
        rc = u8icmp_s(dp, dmax, sp, rp);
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
    } else {
        /* the bytewise model: the difference of the first differing
           bytes, 0 if the first dmax bytes are equal */
        size_t i = 0;
        while (i < dmax && dest[i] && dest[i] == src[i])
            i++;
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(result == (i < dmax ? (int)dest[i] - (int)src[i] : 0));
        /* the libc model for a dest terminated within dmax */
        if (strnlen((const char *)dest, dmax) < dmax)
            FUZZ_ASSERT(
                u8a_sign(result) ==
                u8a_sign(strcmp((const char *)dest, (const char *)src)));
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
