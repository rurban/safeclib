/* wcscat_s: any dest and src contents, dmax <= the size of dest; the
   result, ESUNTERM, the clearing on errors, and nothing written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "wchar/wcscat_s.c"

int main(void) {
    wchar_t dest[4];
    wchar_t src[4];
    wchar_t orig[4];
    rsize_t dmax = NONDET_UINT(4);
    size_t dlen, len, i;
    errno_t rc;

    NONDET_ARRAY(dest, L"x");
    NONDET_ARRAY(src, L"ab");
    ASSUME(dmax <= 4);
    memcpy(orig, dest, sizeof(dest));

    rc = wcscat_s(dest, dmax, src);

    for (dlen = 0; dlen < dmax && orig[dlen]; dlen++)
        ;
    for (len = 0; len < 4 && src[len]; len++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
        for (i = 0; i < 4; i++)
            assert(dest[i] == orig[i]);
        return 0;
    } else if (dlen == dmax) {
        assert(rc == ESUNTERM);
        assert(dest[0] == L'\0');
    } else if (dlen + len < dmax) {
        assert(rc == EOK);
        for (i = 0; i < dlen; i++)
            assert(dest[i] == orig[i]);
        for (i = 0; i <= len; i++)
            assert(dest[dlen + i] == src[i]);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = dlen + len; i < dmax; i++)
            assert(dest[i] == L'\0');
#endif
    } else {
        assert(rc == ESNOSPC);
        assert(dest[0] == L'\0');
    }
#ifdef SAFECLIB_STR_NULL_SLACK
    if (rc != EOK)
        for (i = 0; i < dmax; i++)
            assert(dest[i] == L'\0');
#endif
    for (i = dmax; i < 4; i++)
        assert(dest[i] == orig[i]);
    return 0;
}
