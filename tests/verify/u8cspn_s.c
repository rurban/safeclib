/* u8cspn_s: any dest and src bytes (unterminated within dmax/slen too),
   dmax <= sizeof dest, slen <= sizeof src; neither is read past dmax/slen,
   the count is strcspn() of the bounded strings. */
#include "verify.h"
#include "extu8/u8cspn_s.c"

int main(void) {
    char8_t dest[4];
    char8_t src[3];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(3);
    rsize_t count;
    size_t i, j, expect;
    errno_t rc;

    NONDET_ARRAY(dest, "ab,");
    NONDET_ARRAY(src, {',', ';', '\xc3'});
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));

    rc = u8cspn_s(dest, dmax, src, slen, &count);

    if (dmax == 0 || slen == 0) {
        assert(rc == ESZEROL);
        assert(count == 0);
        return 0;
    }
    assert(rc == EOK);
    for (i = 0; i < dmax && dest[i]; i++) {
        for (j = 0; j < slen && src[j]; j++)
            if (dest[i] == src[j])
                break;
        if (j < slen && src[j])
            break;
    }
    expect = i;
    assert(count == expect);
    return 0;
}
