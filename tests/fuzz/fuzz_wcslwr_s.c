/* libFuzzer harness for wcslwr_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"
#include <ctype.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t slen = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    int null_src = fuzz_op(&in, 16) == 0;
    /* may be unterminated: it is not accessed past slen */
    wchar_t *src = fuzz_wcs(&in, dsz, fuzz_bool(&in));
    wchar_t *orig = fuzz_dup(src, FUZZ_WSZ(dsz));
    errno_t rc;
    size_t i;

    fuzz_init();

    rc = wcslwr_s(null_src ? NULL : src, slen);

    if (slen == 0) {
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(!memcmp(src, orig, FUZZ_WSZ(dsz)));
    } else if (null_src) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!memcmp(src, orig, FUZZ_WSZ(dsz)));
    } else if (slen > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(src, orig, FUZZ_WSZ(dsz)));
    } else {
        /* towlower() up to the first NUL within slen, the rest unchanged */
        size_t len = fuzz_wcsnlen(orig, slen);
        FUZZ_ASSERT(rc == EOK);
        for (i = 0; i < len; i++) {
            FUZZ_ASSERT(src[i] == (wchar_t)towlower((wint_t)orig[i]));
            /* the C locale */
            if ((uint32_t)orig[i] < 128)
                FUZZ_ASSERT(src[i] == tolower(orig[i]));
        }
        FUZZ_ASSERT_UNCHANGED(orig, src, FUZZ_WSZ(len), FUZZ_WSZ(dsz));
    }

    free(orig);
    free(src);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
