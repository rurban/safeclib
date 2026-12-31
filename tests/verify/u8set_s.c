/* u8set_s: dest maybe unterminated, dmax <= sizeof dest, any value; the
   bytes up to the NUL set, the slack cleared, nothing past dmax written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extu8/u8set_s.c"

int main(void) {
    char8_t dest[4];
    char8_t orig[4];
    rsize_t dmax = NONDET_UINT(3);
    int value = NONDET_INT(0xc3);
    size_t i, len;
    errno_t rc;

    NONDET_ARRAY(dest, {'a', 0xc3, 0, 'b'});
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = u8set_s(dest, dmax, value);

    for (len = 0; len < dmax && orig[len]; len++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if ((unsigned)value > 255) {
        assert(rc == ESLEMAX);
    } else {
        assert(rc == EOK);
        for (i = 0; i < len; i++)
            assert(dest[i] == (char8_t)value);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (; i < dmax; i++)
            assert(dest[i] == '\0');
#endif
    }
    if (rc != EOK)
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
