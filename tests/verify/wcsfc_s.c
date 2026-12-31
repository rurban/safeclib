/* wcsfc_s: a single wide char of any value, dmax <= sizeof dest; cps beyond
   Unicode are rejected, the result is terminated and its length in lenp
   with the slack cleared, dest is cleared on errors, nothing is written
   past dmax. Needs VERIFY_UNWIND=130 for the table searches.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/towctrans.c"
#include "extwchar/towfc_s.c"
#include "extwchar/wcsnorm_s.c"
#include "extwchar/wcsfc_s.c"

int main(void) {
    wchar_t dest[7];
    wchar_t orig[7];
    wchar_t src[2];
    rsize_t dmax = NONDET_UINT(6);
    rsize_t len = 99;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, L"abcdef");
    NONDET_ARRAY(src, L"\xc4");
    src[1] = L'\0';
    ASSUME(dmax <= 7);
    memcpy(orig, dest, sizeof(dest));

    rc = wcsfc_s(dest, dmax, src, &len);

    if (dmax == 0) {
        assert(rc == ESZEROL && len == 0);
        assert(!memcmp(dest, orig, sizeof(dest)));
    } else {
        if ((uint32_t)src[0] > 0x10ffff)
            assert(rc == ESLEMAX || rc == ESNOSPC);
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
    assert(rc == EOK && len == 2 && dest[0] == L'a' && dest[1] == 0x308);
#endif
    return 0;
}
