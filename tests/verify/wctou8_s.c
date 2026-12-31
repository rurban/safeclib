/* wctou8_s: any wc, dmax <= sizeof dest; the UTF-8 encoding and its length,
   EILSEQ for surrogates and beyond U+10FFFF, ESNOSPC without room for the
   NUL, the clearing on errors, nothing past dmax written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "verify_u8b.h"
#include "extu8/wctou8_s.c"

int main(void) {
    char8_t dest[5];
    char8_t orig[5];
    rsize_t dmax = NONDET_UINT(5);
    wchar_t wc = (wchar_t)NONDET_INT(0x20ac);
    int retval = 99;
    int i, b;
    errno_t rc;

    NONDET_ARRAY(dest, "abcd");
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = wctou8_s(&retval, dest, dmax, wc);

    b = u8b_cplen((uint32_t)wc);
    if (dmax == 0) {
        assert(rc == ESZEROL);
        for (i = 0; i < (int)sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    } else if (!b || (rsize_t)b >= dmax) {
        assert(rc == (b ? ESNOSPC : EILSEQ));
        assert(retval == -1);
        assert(dest[0] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < (int)dmax; i++)
            assert(dest[i] == '\0');
#endif
    } else {
        assert(rc == EOK);
        assert(retval == b);
        for (i = 0; i < b; i++)
            assert(dest[i] == u8b_byte((uint32_t)wc, i));
#ifdef SAFECLIB_STR_NULL_SLACK
        for (; i < (int)dmax; i++)
            assert(dest[i] == '\0');
#else
        assert(dest[b] == '\0');
#endif
    }
    for (i = (int)dmax; i < (int)sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
