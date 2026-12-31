/* wcscpy_s: any src, dmax <= the size of dest; the result, the clearing on
   errors, and nothing written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "wchar/wcscpy_s.c"

int main(void) {
    wchar_t dest[4];
    wchar_t src[4];
    wchar_t orig[4];
    rsize_t dmax = NONDET_UINT(3);
    size_t len, i;
    errno_t rc;

    NONDET_ARRAY(dest, L"xyz");
    NONDET_ARRAY(src, L"ab");
    /* src may be unterminated: it is not read past dmax <= its size */
    ASSUME(dmax <= 4);
    memcpy(orig, dest, sizeof(dest));

    rc = wcscpy_s(dest, dmax, src);

    for (len = 0; len < 4 && src[len]; len++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (len < dmax) {
        assert(rc == EOK);
        for (i = 0; i <= len; i++)
            assert(dest[i] == src[i]);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (; i < dmax; i++)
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
