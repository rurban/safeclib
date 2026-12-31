/* wcsncpy_s: any src, dmax <= the size of dest, any slen; the result, the
   clearing on errors, and nothing written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "wchar/wcsncpy_s.c"

int main(void) {
    wchar_t dest[4];
    wchar_t src[4];
    wchar_t orig[4];
    rsize_t dmax = NONDET_UINT(3);
    rsize_t slen = NONDET_UINT(2);
    size_t len, i, m;
    errno_t rc;

    NONDET_ARRAY(dest, L"xyz");
    NONDET_ARRAY(src, L"abc");
    ASSUME(dmax <= 4);
    /* src is read up to min(slen, dmax) wide chars or its NUL */
    ASSUME(slen <= 4 || slen > RSIZE_MAX_WSTR);
    memcpy(orig, dest, sizeof(dest));

    rc = wcsncpy_s(dest, dmax, src, slen);

    m = slen < dmax ? slen : dmax;
    for (len = 0; len < m && src[len]; len++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
        for (i = 0; i < 4; i++)
            assert(dest[i] == orig[i]);
        return 0;
    } else if (slen == 0) {
        assert(rc == EOK);
        assert(dest[0] == L'\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < dmax; i++)
            assert(dest[i] == L'\0');
#endif
    } else if (slen > RSIZE_MAX_WSTR) {
        assert(rc == ESLEMAX);
        assert(dest[0] == L'\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < dmax; i++)
            assert(dest[i] == L'\0');
#endif
    } else if (len < dmax) {
        /* stopped at the NUL of src or after slen wide chars */
        assert(rc == EOK);
        for (i = 0; i < len; i++)
            assert(dest[i] == src[i]);
        assert(dest[len] == L'\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = len; i < dmax; i++)
            assert(dest[i] == L'\0');
#endif
    } else {
        assert(rc == ESNOSPC);
        assert(dest[0] == L'\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < dmax; i++)
            assert(dest[i] == L'\0');
#endif
    }
    for (i = dmax; i < 4; i++)
        assert(dest[i] == orig[i]);
    return 0;
}
