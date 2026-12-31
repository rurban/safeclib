/* libFuzzer harness for wcsset_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    int null_dest = fuzz_op(&in, 16) == 0;
    wchar_t value = fuzz_wchar(&in);
    /* may be unterminated: it is not accessed past dmax */
    wchar_t *dest = fuzz_wcs(&in, dsz, fuzz_bool(&in));
    wchar_t *orig = fuzz_dup(dest, FUZZ_WSZ(dsz));
    errno_t rc;
    size_t i;

    fuzz_init();

    rc = wcsset_s(null_dest ? NULL : dest, dmax, value);

    if (null_dest) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!memcmp(dest, orig, FUZZ_WSZ(dsz)));
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(dest, orig, FUZZ_WSZ(dsz)));
    } else if (value > 0x10ffff || dmax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(dest, orig, FUZZ_WSZ(dsz)));
    } else {
        /* all chars before the first NUL within dmax are set, the rest up
           to dmax is cleared */
        size_t len = fuzz_wcsnlen(orig, dmax);
        FUZZ_ASSERT(rc == EOK);
        for (i = 0; i < len; i++)
            FUZZ_ASSERT(dest[i] == value);
        for (; i < dmax; i++) {
#ifdef SAFECLIB_STR_NULL_SLACK
            FUZZ_ASSERT(dest[i] == L'\0');
#else
            FUZZ_ASSERT(dest[i] == orig[i]);
#endif
        }
        FUZZ_ASSERT_UNCHANGED(orig, dest, FUZZ_WSZ(dmax), FUZZ_WSZ(dsz));
    }

    free(orig);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
