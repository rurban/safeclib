/* wcsset_s: unterminated dest, dmax <= sizeof dest, any value; the chars
   before the first NUL within dmax are set, the rest up to dmax is cleared,
   nothing past dmax is written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/wcsset_s.c"

int main(void) {
    wchar_t dest[4];
    wchar_t orig[4];
    rsize_t dmax = NONDET_UINT(3);
    wchar_t value = NONDET_INT(L'x');
    size_t len, i;
    errno_t rc;

    NONDET_ARRAY(dest, L"ab");
    ASSUME(dmax <= 4);
    memcpy(orig, dest, sizeof(dest));

    rc = wcsset_s(dest, dmax, value);

    if (dmax == 0) {
        assert(rc == ESZEROL);
        assert(!memcmp(dest, orig, sizeof(dest)));
    } else if (value > 0x10ffff) {
        assert(rc == ESLEMAX);
        assert(!memcmp(dest, orig, sizeof(dest)));
    } else {
        for (len = 0; len < dmax && orig[len]; len++)
            ;
        assert(rc == EOK);
        for (i = 0; i < len; i++)
            assert(dest[i] == value);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (; i < dmax; i++)
            assert(dest[i] == L'\0');
#endif
        for (i = dmax; i < 4; i++)
            assert(dest[i] == orig[i]);
    }
    return 0;
}
