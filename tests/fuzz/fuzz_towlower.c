/* libFuzzer harness for towlower, see fuzz.h. safeclib's replacement for
   the libc towlower() (built without HAVE_TOWLOWER) is
   wc < 128 ? tolower(wc) : _towcase(wc, 1), see tests/test_towlower.c.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"
#include <ctype.h>
#include <locale.h>

#ifndef SAFECLIB_DISABLE_WCHAR
/* from towctrans.c */
uint32_t _towcase(uint32_t wc, int lower);
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_WCHAR
    static int utf8 = -1;
    fuzz_in in = {data, size};

    fuzz_init();
    /* compare with the libc towlower for all of Unicode */
    if (utf8 < 0)
        utf8 = setlocale(LC_CTYPE, "C.UTF-8") != NULL;
    while (fuzz_more(&in)) {
        const uint32_t c = (uint32_t)fuzz_wchar(&in);
        const uint32_t l = c < 128 ? (uint32_t)tolower((int)c) : _towcase(c, 1);
#ifndef HAVE_TOWLOWER
        FUZZ_ASSERT((uint32_t)towlower(c) == l);
#endif
        /* surrogates and beyond Unicode stay */
        if (c > 0x10ffff || (c >= 0xd800 && c < 0xe000))
            FUZZ_ASSERT(l == c);
        else if (utf8 > 0)
            FUZZ_ASSERT(l == (uint32_t)towlower((wint_t)c));
        /* the lowercase is lowercase */
        FUZZ_ASSERT((l < 128 ? (uint32_t)tolower((int)l) : _towcase(l, 1)) ==
                    l);
    }
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
