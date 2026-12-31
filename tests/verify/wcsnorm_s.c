/* wcsnorm_s: a single wide char of any value, any mode, dmax <= sizeof
   dest; the argument errors, cps beyond Unicode are rejected, the result is
   terminated and its length in lenp with the slack cleared, dest is cleared
   on errors, nothing is written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/wcsnorm_s.c"

int main(void) {
    wchar_t dest[7];
    wchar_t orig[7];
    wchar_t src[2];
    rsize_t dmax = NONDET_UINT(6);
    unsigned mode = NONDET_UINT(WCSNORM_NFC);
    rsize_t len = 99;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, L"abcdef");
    NONDET_ARRAY(src, L"\xc4");
    src[1] = L'\0';
    ASSUME(dmax <= 7);
    ASSUME(mode <= WCSNORM_NFKC);
    memcpy(orig, dest, sizeof(dest));

    rc = wcsnorm_s(dest, dmax, src, (wcsnorm_mode_t)mode, &len);

    if (dmax == 0) {
        assert(rc == ESZEROL);
        assert(!memcmp(dest, orig, sizeof(dest)));
    } else if (dmax < 5) {
        assert(rc == ESLEMIN && dest[0] == L'\0');
        for (i = 1; i < 7; i++)
            assert(dest[i] == orig[i]);
#ifndef HAVE_NORM_COMPAT
    } else if (mode >= WCSNORM_NFKD) {
        assert(rc == EOF && dest[0] == L'\0');
#endif
    } else {
        if ((uint32_t)src[0] > 0x10ffff)
            assert(rc == ESLEMAX);
        else
            assert(rc == EOK || rc == ESNOSPC);
        if (rc == EOK) {
            assert(len < dmax && len <= 4);
            for (i = 0; i < len; i++)
                assert(dest[i] != L'\0');
            for (; i < dmax; i++)
                assert(dest[i] == L'\0');
        } else {
            for (i = 0; i < dmax; i++)
                assert(dest[i] == L'\0');
        }
        for (i = dmax; i < 7; i++)
            assert(dest[i] == orig[i]);
    }
#ifndef VERIFY_NONDET
    /* NFC of a composed char is itself */
    assert(rc == EOK && len == 1 && dest[0] == 0xc4);
#endif
    return 0;
}
