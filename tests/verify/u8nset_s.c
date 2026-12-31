/* u8nset_s: dest maybe unterminated, dmax <= sizeof dest, any value and n;
   at most n bytes up to the NUL set, the slack cleared when the NUL was
   reached, nothing past dmax written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extu8/u8nset_s.c"

int main(void) {
    char8_t dest[4];
    char8_t orig[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t n = NONDET_UINT(2);
    int value = NONDET_INT('x');
    size_t i, len, k;
    errno_t rc;

    NONDET_ARRAY(dest, {'a', 'b', 0, 'c'});
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = u8nset_s(dest, dmax, value, n);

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
            assert(dest[i] == (char8_t)value);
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
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
