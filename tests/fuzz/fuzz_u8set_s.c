/* libFuzzer harness for u8set_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if defined(SAFECLIB_ENABLE_U8) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    const int nulldest = fuzz_op(&in, 16) == 0;
    /* mostly a byte, else beyond 255 or negative */
    int value = fuzz_op(&in, 8) ? (int)(uint8_t)fuzz_char(&in)
                                : (int)(int16_t)fuzz_u16(&in);
    /* dest may be unterminated: it is not read past dmax */
    char8_t *buf = u8b_str(&in, dsz, fuzz_bool(&in));
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    size_t i;
    errno_t rc;

    fuzz_init();
    rc = u8set_s(nulldest ? NULL : buf, dmax, value);

    if (nulldest) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    } else if (dmax > RSIZE_MAX_STR || (unsigned)value > 255) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    } else {
        const size_t len = strnlen((const char *)orig, dmax);
        FUZZ_ASSERT(rc == EOK);
        for (i = 0; i < len; i++)
            FUZZ_ASSERT(buf[i] == (char8_t)value);
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_ASSERT(u8b_zero(buf, len, dmax));
#else
        FUZZ_ASSERT_UNCHANGED(orig, buf, len, dmax);
#endif
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
    }

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
