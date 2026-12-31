/* strzero_s: any dest, dmax <= sizeof dest; dest[0..dmax) cleared, nothing
   written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strzero_s.c"

int main(void) {
    char dest[4];
    char orig[4];
    rsize_t dmax = NONDET_UINT(3);
    size_t len, i;
    errno_t rc;

    NONDET_ARRAY(dest, "xy");
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = strzero_s(dest, dmax);

    for (len = 0; len < dmax && orig[len]; len++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    } else {
        assert(rc == EOK);
        for (i = 0; i < len; i++)
            assert(dest[i] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (; i < dmax; i++)
            assert(dest[i] == '\0');
#endif
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
