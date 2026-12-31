/* libFuzzer harness for towupper, see fuzz.h. safeclib's replacement for
   the libc towupper() (built without HAVE_TOWUPPER, or as _towupper()
   without HAVE_TOWUPPER_OK, used by wcsupr_s()) is
   wc < 128 ? toupper(wc) : _towcase(wc, 0), see tests/test_towupper.c.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"
#include <ctype.h>
#include <locale.h>

#ifndef SAFECLIB_DISABLE_WCHAR
/* from towctrans.c */
uint32_t _towcase(uint32_t wc, int lower);
uint32_t _towupper(uint32_t wc);
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_WCHAR
    static int utf8 = -1;
    fuzz_in in = {data, size};

    fuzz_init();
    /* compare with the libc towupper for all of Unicode */
    if (utf8 < 0)
        utf8 = setlocale(LC_CTYPE, "C.UTF-8") != NULL;
    while (fuzz_more(&in)) {
        const uint32_t c = (uint32_t)fuzz_wchar(&in);
        const uint32_t u = _towupper(c);
        FUZZ_ASSERT(u ==
                    (c < 128 ? (uint32_t)toupper((int)c) : _towcase(c, 0)));
#ifndef HAVE_TOWUPPER
        FUZZ_ASSERT((uint32_t)towupper(c) == u);
#endif
        /* surrogates and beyond Unicode stay */
        if (c > 0x10ffff || (c >= 0xd800 && c < 0xe000))
            FUZZ_ASSERT(u == c);
        else if (utf8 > 0)
            FUZZ_ASSERT(u == (uint32_t)towupper((wint_t)c));
        /* the uppercase is uppercase */
        FUZZ_ASSERT(_towupper(u) == u);
    }
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
