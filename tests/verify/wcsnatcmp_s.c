/* wcsnatcmp_s: unterminated dest and src, dmax/smax <= their sizes, any wide
   chars: no read past dmax/smax, EOK or ESUNTERM. iswdigit() and iswspace()
   are unconstrained for esbmc, natively the results are checked.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/towctrans.c"
#include "extwchar/towfc_s.c"
#include "extwchar/wcsnorm_s.c"
#include "extwchar/wcsfc_s.c"
#include "extwchar/wcsnatcmp_s.c"

int main(void) {
    wchar_t dest[4];
    wchar_t src[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t smax = NONDET_UINT(4);
    int result = 5;
    errno_t rc;

    NONDET_ARRAY(dest, L"a10");
    NONDET_ARRAY(src, L"a9");
    ASSUME(dmax <= 4);
    ASSUME(smax <= 4);

    rc = wcsnatcmp_s(dest, dmax, src, smax, &result);

    if (dmax == 0 || smax == 0) {
        assert(rc == ESZEROL && result == 0);
    } else {
        assert(rc == EOK || rc == ESUNTERM);
        if (rc == ESUNTERM)
            assert(result == 0);
    }
#ifndef VERIFY_NONDET
    /* the longer number is greater */
    assert(rc == EOK && result > 0);
    rc = wcsnatcmp_s(src, smax, dest, dmax, &result);
    assert(rc == EOK && result < 0);
#endif
    return 0;
}
