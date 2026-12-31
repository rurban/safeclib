/* libFuzzer harness for u8pbrk_s, see fuzz.h.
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
    /* both may be unterminated: they are not read past dmax/slen */
    char8_t *buf = u8b_str(&in, dsz, fuzz_bool(&in));
    char8_t *sbuf = u8b_str(&in, ssz, fuzz_bool(&in));
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    char8_t *first = buf; /* not NULL */
    errno_t rc;

    fuzz_init();
    if (mode == 0)
        rc = u8pbrk_s(buf, dmax, sbuf, slen, U8B_NULL(char8_t **));
    else
        rc = u8pbrk_s(mode == 1 ? NULL : buf, dmax, mode == 2 ? NULL : sbuf,
                      slen, &first);

    FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    if (mode == 0) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (mode <= 2) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(first == NULL);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(first == NULL);
    } else if (dmax > RSIZE_MAX_STR || slen > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(first == NULL);
    } else if (slen == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(first == NULL);
    } else {
        const size_t len = strnlen((const char *)orig, dmax);
        const size_t setlen = strnlen((const char *)sbuf, slen);
        size_t i;
        for (i = 0; i < len; i++)
            if (memchr(sbuf, orig[i], setlen))
                break;
        if (i < len) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(first == buf + i);
        } else {
            FUZZ_ASSERT(rc == ESNOTFND);
            FUZZ_ASSERT(first == NULL);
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
