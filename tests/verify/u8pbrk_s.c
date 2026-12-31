/* u8pbrk_s: dest and src maybe unterminated, dmax/slen <= their sizes; the
   first byte of the dest string in the src set.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extu8/u8pbrk_s.c"

int main(void) {
    char8_t dest[4];
    char8_t src[3];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(3);
    char8_t *first = dest;
    char8_t *expect = NULL;
    size_t i, j, len, setlen;
    errno_t rc;

    NONDET_ARRAY(dest, {'a', 0xc3, 0xa4, 0});
    NONDET_ARRAY(src, {'b', 0xa4, 0});
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));

    rc = u8pbrk_s(dest, dmax, src, slen, &first);

    for (len = 0; len < dmax && dest[len]; len++)
        ;
    for (setlen = 0; setlen < slen && src[setlen]; setlen++)
        ;
    if (dmax == 0 || slen == 0) {
        assert(rc == ESZEROL && first == NULL);
    } else {
        for (i = 0; i < len && !expect; i++)
            for (j = 0; j < setlen; j++)
                if (dest[i] == src[j]) {
                    expect = dest + i;
                    break;
                }
        assert(rc == (expect ? EOK : ESNOTFND));
        assert(first == expect);
    }
    return 0;
}
