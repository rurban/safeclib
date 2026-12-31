/* libFuzzer harness for u8cspn_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, 16);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    rsize_t slen = fuzz_dmax(&in, ssz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    /* both are read up to the NUL or dmax/slen bytes: unterminated is
       fine */
    char8_t *dest = fuzz_u8text(&in, dsz, fuzz_bool(&in), 1);
    char8_t *src = fuzz_u8text(&in, ssz, fuzz_bool(&in), 1);
    char8_t *dorig = (char8_t *)fuzz_dup(dest, dsz);
    char8_t *sorig = (char8_t *)fuzz_dup(src, ssz);
    rsize_t count = 7;
    errno_t rc;

    fuzz_init();
    {
        const char8_t *dp = mode == 0 ? NULL : dest;
        const char8_t *sp = mode == 1 ? NULL : src;
        rsize_t *cp = mode == 2 ? NULL : &count;
        rc = u8cspn_s(dp, dmax, sp, slen, cp);
    }

    FUZZ_ASSERT(!memcmp(dest, dorig, dsz));
    FUZZ_ASSERT(!memcmp(src, sorig, ssz));
    if (mode <= 2) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(mode == 2 || count == 0);
    } else if (dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (dmax ? ESLEMAX : ESZEROL));
        FUZZ_ASSERT(count == 0);
    } else if (slen == 0 || slen > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (slen ? ESLEMAX : ESZEROL));
        FUZZ_ASSERT(count == 0);
    } else {
        /* the bytewise libc model on the NUL-terminated copies */
        char8_t *d = u8a_cstr(dest, dmax);
        char8_t *s = u8a_cstr(src, slen);
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(count == strcspn((const char *)d, (const char *)s));
        free(s);
        free(d);
    }

    free(sorig);
    free(dorig);
    free(src);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
