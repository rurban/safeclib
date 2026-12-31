/* u8zero_s: dest maybe unterminated, dmax <= sizeof dest; the bytes up to
   the NUL and the slack within dmax are cleared, nothing past dmax written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extu8/u8zero_s.c"

int main(void) {
    char8_t dest[4];
    char8_t orig[4];
    rsize_t dmax = NONDET_UINT(3);
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, {'a', 0xc3, 0xa4, 'b'});
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = u8zero_s(dest, dmax);

    if (dmax == 0) {
        assert(rc == ESZEROL);
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    } else {
        assert(rc == EOK);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
#endif
        for (i = dmax; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    }
    return 0;
}
