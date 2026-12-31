/* libFuzzer harness for wcsupr_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"
#include <ctype.h>
#include <locale.h>

#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
#ifndef HAVE_TOWUPPER_OK
/* our towupper replacement, from towctrans.c */
uint32_t _towupper(uint32_t wc);
#define TOWUPPER(wc) _towupper(wc)
#else
#define TOWUPPER(wc) towupper(wc)
#endif
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    static int utf8 = -1;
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
    /* compare with the libc towupper for all of Unicode */
    if (utf8 < 0)
        utf8 = setlocale(LC_CTYPE, "C.UTF-8") != NULL;

    rc = wcsupr_s(null_src ? NULL : src, slen);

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
        /* uppercased up to the first NUL within slen, the rest unchanged */
        size_t len = fuzz_wcsnlen(orig, slen);
        FUZZ_ASSERT(rc == EOK);
        for (i = 0; i < len; i++) {
            const uint32_t c = (uint32_t)orig[i];
            FUZZ_ASSERT((uint32_t)src[i] == TOWUPPER(c));
            if (c < 128)
                FUZZ_ASSERT(src[i] == toupper((int)c));
            else if (c > 0x10ffff || (c >= 0xd800 && c < 0xe000))
                FUZZ_ASSERT((uint32_t)src[i] == c);
            else if (utf8 > 0)
                FUZZ_ASSERT(src[i] == (wchar_t)towupper((wint_t)c));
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
