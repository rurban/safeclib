/* strnset_s: any dest, dmax <= sizeof dest, any value and n; at most n
   chars of the string set to value, the slack after a reached terminator
   cleared, nothing written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strnset_s.c"

int main(void) {
    char dest[4];
    char orig[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t n = NONDET_UINT(1);
    int value = NONDET_INT('a');
    size_t len, k, i;
    errno_t rc;

    NONDET_ARRAY(dest, "xy");
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = strnset_s(dest, dmax, value, n);

    for (len = 0; len < dmax && orig[len]; len++)
        ;
    k = n < len ? n : len;
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if ((unsigned)value > 255) {
        assert(rc == ESLEMAX);
    } else if (n > dmax) {
        assert(rc == ESNOSPC);
    } else {
        assert(rc == EOK);
        for (i = 0; i < k; i++)
            assert(dest[i] == (char)value);
#ifdef SAFECLIB_STR_NULL_SLACK
        if (k == len)
            for (i = len; i < dmax; i++)
                assert(dest[i] == '\0');
        else
#endif
            for (i = k; i < dmax; i++)
                assert(dest[i] == orig[i]);
    }
    if (rc != EOK)
        for (i = 0; i < dmax; i++)
            assert(dest[i] == orig[i]);
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
