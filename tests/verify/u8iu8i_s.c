/* u8iu8i_s: any dest and src bytes (unterminated within dmax/slen too),
   dmax <= sizeof dest, slen <= sizeof src; neither is read past dmax/slen,
   the first byte match of the bounded src in the bounded dest. */
#include "verify.h"
#include "extu8/u8str_s.c"
#include "extu8/u8iu8i_s.c"

int main(void) {
    char8_t dest[4];
    char8_t src[2];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    char8i_t *sub;
    size_t dlen, len, p, i;
    errno_t rc;

    NONDET_ARRAY(dest, "abc");
    NONDET_ARRAY(src, {'b', 'c'});
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));

    rc = u8iu8i_s(dest, dmax, src, slen, &sub);

    if (dmax == 0) {
        assert(rc == ESZEROL);
        assert(sub == NULL);
        return 0;
    }
    for (dlen = 0; dlen < dmax && dest[dlen]; dlen++)
        ;
    for (len = 0; len < slen && src[len]; len++)
        ;
    if (!src[0]) {
        assert(rc == EOK);
        assert(sub == dest);
    } else if (slen == 0) {
        assert(rc == ESZEROL);
    } else {
        for (p = 0; p + len <= dlen; p++) {
            for (i = 0; i < len; i++)
                if (dest[p + i] != src[i])
                    break;
            if (i == len)
                break;
        }
        if (p + len <= dlen) {
            assert(rc == EOK);
            assert(sub == dest + p);
        } else {
            assert(rc == ESNOTFND);
            assert(sub == NULL);
        }
    }
    return 0;
}
