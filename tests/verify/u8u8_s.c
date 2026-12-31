/* u8u8_s: dest and src maybe unterminated, dmax/slen <= their sizes; the
   first occurrence of the src string in the dest string, src "" at dest,
   ESZEROL for slen 0 with a non-empty src.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extu8/u8str_s.c"
#include "extu8/u8u8_s.c"

int main(void) {
    char8_t dest[4];
    char8_t src[3];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    char8_t *sub = dest;
    char8_t *expect = NULL;
    size_t i, j, len, sublen;
    errno_t rc;

    NONDET_ARRAY(dest, {'a', 0xc3, 0xa4, 0});
    NONDET_ARRAY(src, {0xc3, 0xa4, 0});
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));

    rc = u8u8_s(dest, dmax, src, slen, &sub);

    for (len = 0; len < dmax && dest[len]; len++)
        ;
    for (sublen = 0; sublen < slen && src[sublen]; sublen++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL && sub == NULL);
    } else if (!src[0]) {
        assert(rc == EOK && sub == dest);
    } else if (slen == 0) {
        assert(rc == ESZEROL && sub == NULL);
    } else {
        for (i = 0; i + sublen <= len && !expect; i++) {
            for (j = 0; j < sublen; j++)
                if (dest[i + j] != src[j])
                    break;
            if (j == sublen)
                expect = dest + i;
        }
        assert(rc == (expect ? EOK : ESNOTFND));
        assert(sub == expect);
    }
    return 0;
}
