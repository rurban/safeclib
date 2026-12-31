/* wcsncat_s: any dest and src contents, dmax <= the size of dest, any
   slen; the result, ESUNTERM, the slen 0 special case, the clearing on
   errors, and nothing written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "wchar/wcsnlen_s.c"
#include "wchar/wcsncat_s.c"

int main(void) {
    wchar_t dest[4];
    wchar_t src[4];
    wchar_t orig[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    size_t dlen, len, left, m, i;
    errno_t rc;

    NONDET_ARRAY(dest, L"x");
    NONDET_ARRAY(src, L"abc");
    ASSUME(dmax <= 4);
    /* src is read up to slen wide chars or its NUL */
    ASSUME(slen <= 4 || slen > RSIZE_MAX_WSTR);
    memcpy(orig, dest, sizeof(dest));

    rc = wcsncat_s(dest, dmax, src, slen);

    for (dlen = 0; dlen < dmax && orig[dlen]; dlen++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
        for (i = 0; i < 4; i++)
            assert(dest[i] == orig[i]);
        return 0;
    }
    if (slen > RSIZE_MAX_WSTR) {
        /* nulls the dest string */
        assert(rc == ESLEMAX);
        for (i = 0; i < dlen; i++)
            assert(dest[i] == L'\0');
        for (i = dlen; i < 4; i++)
            assert(dest[i] == orig[i]);
        return 0;
    }
    if (slen == 0) {
        /* as in the msvcrt: EOK when dest is terminated, but cleared */
        assert(rc == (dlen < dmax ? EOK : ESZEROL));
        assert(dest[0] == L'\0');
    } else if (dlen == dmax) {
        assert(rc == ESUNTERM);
        assert(dest[0] == L'\0');
    } else {
        left = dmax - dlen;
        m = slen < left ? slen : left;
        for (len = 0; len < m && src[len]; len++)
            ;
        if (len < left) {
            assert(rc == EOK);
            for (i = 0; i < dlen; i++)
                assert(dest[i] == orig[i]);
            for (i = 0; i < len; i++)
                assert(dest[dlen + i] == src[i]);
            assert(dest[dlen + len] == L'\0');
#ifdef SAFECLIB_STR_NULL_SLACK
            for (i = dlen + len; i < dmax; i++)
                assert(dest[i] == L'\0');
#endif
        } else {
            assert(rc == ESNOSPC);
            assert(dest[0] == L'\0');
        }
    }
#ifdef SAFECLIB_STR_NULL_SLACK
    if (rc != EOK || slen == 0)
        for (i = 0; i < dmax; i++)
            assert(dest[i] == L'\0');
#endif
    for (i = dmax; i < 4; i++)
        assert(dest[i] == orig[i]);
    return 0;
}
