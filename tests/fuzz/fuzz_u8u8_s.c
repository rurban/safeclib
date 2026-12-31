/* libFuzzer harness for u8u8_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if defined(SAFECLIB_ENABLE_U8) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, 16);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    rsize_t slen = fuzz_dmax(&in, ssz, RSIZE_MAX_STR);
    const unsigned mode = fuzz_op(&in, 16);
    /* both may be unterminated: they are not read past dmax/slen. With
       slen 0 *src is still read, to allow src "". */
    char8_t *buf = u8b_str(&in, dsz, fuzz_bool(&in));
    char8_t *sbuf = u8b_str(&in, ssz ? ssz : 1, fuzz_bool(&in));
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    const char8_t *src = sbuf;
    char8_t *sub = buf; /* not NULL */
    errno_t rc;

    fuzz_init();
    if (mode == 3 && dsz) { /* src is dest */
        src = buf;
        if (dmax > dsz)
            dmax = dsz;
        if (slen > dmax)
            slen = dmax;
    }
    if (mode == 0)
        rc = u8u8_s(buf, dmax, src, slen, U8B_NULL(char8_t **));
    else
        rc = u8u8_s(mode == 1 ? NULL : buf, dmax, mode == 2 ? NULL : src, slen,
                    &sub);

    FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    if (mode == 0) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (mode <= 2) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(sub == NULL);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(sub == NULL);
    } else if (dmax > RSIZE_MAX_STR || slen > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(sub == NULL);
    } else if (src == buf || !src[0]) {
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(sub == buf);
    } else if (slen == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(sub == NULL);
    } else {
        const size_t len = strnlen((const char *)orig, dmax);
        const size_t sublen = strnlen((const char *)src, slen);
        size_t i;
        for (i = 0; i + sublen <= len; i++)
            if (!memcmp(orig + i, src, sublen))
                break;
        if (i + sublen <= len) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(sub == buf + i);
        } else {
            FUZZ_ASSERT(rc == ESNOTFND);
            FUZZ_ASSERT(sub == NULL);
        }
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
