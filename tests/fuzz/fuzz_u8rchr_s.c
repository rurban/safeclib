/* libFuzzer harness for u8rchr_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if defined(SAFECLIB_ENABLE_U8) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    const unsigned mode = fuzz_op(&in, 16);
    /* mostly a byte, else 0, beyond 255 or negative */
    unsigned chmode = fuzz_op(&in, 8);
    int ch = chmode > 1   ? (int)(uint8_t)fuzz_char(&in)
             : chmode > 0 ? 0
                          : (int)(int16_t)fuzz_u16(&in);
    /* dest may be unterminated: it is not read past dmax */
    char8_t *buf = u8b_str(&in, dsz, fuzz_bool(&in));
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    char8_t *result = (char8_t *)orig; /* not NULL */
    errno_t rc;

    fuzz_init();
    if (mode == 0)
        rc = u8rchr_s(buf, dmax, ch, U8B_NULL(char8_t **));
    else
        rc = u8rchr_s(mode == 1 ? NULL : buf, dmax, ch, &result);

    FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    if (mode == 0) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (mode == 1) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(result == NULL);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(result == NULL);
    } else if (dmax > RSIZE_MAX_STR || ch > 255) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(result == NULL);
    } else {
        const size_t len = strnlen((const char *)orig, dmax);
        /* the NUL is part of the string */
        size_t i = len < dmax ? len + 1 : dmax;
        if (!len) {
            FUZZ_ASSERT(rc == ESZEROL);
            FUZZ_ASSERT(result == NULL);
        } else {
            while (i > 0 && orig[i - 1] != (char8_t)ch)
                i--;
            if (i) {
                FUZZ_ASSERT(rc == EOK);
                FUZZ_ASSERT(result == buf + i - 1);
            } else {
                FUZZ_ASSERT(rc == ESNOTFND);
                FUZZ_ASSERT(result == NULL);
            }
        }
    }

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
