/* wcsnset_s: unterminated dest, dmax <= sizeof dest, any n and value; the
   first n chars before a NUL are set, the slack after a NUL is cleared,
   n > dmax clears dest, nothing past dmax is written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/wcsnset_s.c"

int main(void) {
    wchar_t dest[4];
    wchar_t orig[4];
    rsize_t dmax = NONDET_UINT(3);
    rsize_t n = NONDET_UINT(2);
    wchar_t value = NONDET_INT(L'x');
    size_t len, i;
    errno_t rc;

    NONDET_ARRAY(dest, L"ab");
    ASSUME(dmax <= 4);
    memcpy(orig, dest, sizeof(dest));

    rc = wcsnset_s(dest, dmax, value, n);

    if (dmax == 0) {
        assert(rc == ESZEROL);
        assert(!memcmp(dest, orig, sizeof(dest)));
    } else if (value > 0x10ffff) {
        assert(rc == ESLEMAX);
        assert(!memcmp(dest, orig, sizeof(dest)));
    } else if (n > dmax) {
        assert(rc == ESNOSPC);
        for (i = 0; i < dmax; i++)
            assert(dest[i] == L'\0');
    } else {
        for (len = 0; len < n && orig[len]; len++)
            ;
        assert(rc == EOK);
        for (i = 0; i < len; i++)
            assert(dest[i] == value);
        for (; i < dmax; i++) {
#ifdef SAFECLIB_STR_NULL_SLACK
            if (!orig[len])
                assert(dest[i] == L'\0');
            else
#endif
                assert(dest[i] == orig[i]);
        }
    }
    for (i = dmax; i < 4; i++)
        assert(dest[i] == orig[i]);
    return 0;
}
