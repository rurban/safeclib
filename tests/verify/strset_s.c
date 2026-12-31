/* strset_s: any dest, dmax <= sizeof dest, any value; the string set to
   value, the slack cleared, nothing written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strset_s.c"

int main(void) {
    char dest[4];
    char orig[4];
    rsize_t dmax = NONDET_UINT(4);
    int value = NONDET_INT('a');
    size_t len, i;
    errno_t rc;

    NONDET_ARRAY(dest, "xy");
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = strset_s(dest, dmax, value);

    for (len = 0; len < dmax && orig[len]; len++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if ((unsigned)value > 255) {
        assert(rc == ESLEMAX);
    } else {
        assert(rc == EOK);
        for (i = 0; i < len; i++)
            assert(dest[i] == (char)value);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (; i < dmax; i++)
            assert(dest[i] == '\0');
#endif
    }
    if (rc != EOK)
        for (i = 0; i < dmax; i++)
            assert(dest[i] == orig[i]);
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
