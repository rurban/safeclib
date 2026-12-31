/* u8spn_s: dest and src maybe unterminated, dmax/slen <= their sizes; the
   length of the dest prefix of bytes in the src set.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extu8/u8spn_s.c"

int main(void) {
    char8_t dest[4];
    char8_t src[3];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(3);
    rsize_t count = 99;
    size_t i, j, len, setlen;
    errno_t rc;

    NONDET_ARRAY(dest, {'a', 0xa4, 'b', 0});
    NONDET_ARRAY(src, {'a', 0xa4, 0});
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));

    rc = u8spn_s(dest, dmax, src, slen, &count);

    for (len = 0; len < dmax && dest[len]; len++)
        ;
    for (setlen = 0; setlen < slen && src[setlen]; setlen++)
        ;
    if (dmax == 0 || slen == 0) {
        assert(rc == ESZEROL && count == 0);
    } else {
        for (i = 0; i < len; i++) {
            for (j = 0; j < setlen; j++)
                if (dest[i] == src[j])
                    break;
            if (j == setlen)
                break;
        }
        assert(rc == EOK);
        assert(count == i);
    }
    return 0;
}
