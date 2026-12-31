/* u8cat_s: any dest and src bytes (valid and invalid UTF-8), dmax <=
   sizeof dest; ESUNTERM, the result, EILSEQ on illegal sequences, the
   clearing on errors, and nothing written past dmax. */
#include "verify.h"
#include "verify_u8a.h"
#include "extu8/u8cat_s.c"

int main(void) {
    char8_t dest[5];
    char8_t src[4];
    char8_t orig[5];
    rsize_t dmax = NONDET_UINT(5);
    size_t dlen, p, i;
    errno_t rc, expect;

    NONDET_ARRAY(dest, "x");
    NONDET_ARRAY(src, "\xc3\xa4"
                      "a");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(src[3] == '\0'); /* src is a string */
    memcpy(orig, dest, sizeof(dest));

    rc = u8cat_s(dest, dmax, src);

    for (dlen = 0; dlen < dmax && orig[dlen]; dlen++)
        ;
    for (p = 0;;) {
        int len;
        if (dlen == dmax) {
            expect = ESUNTERM;
            break;
        }
        if (dlen + p >= dmax) {
            expect = ESNOSPC;
            break;
        }
        if (!src[p]) {
            expect = EOK;
            break;
        }
        len = v_seqlen(src + p, sizeof(src) - p);
        if (!len) {
            expect = EILSEQ;
            break;
        }
        p += (size_t)len;
    }
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else {
        assert(rc == expect);
        if (rc == EOK) {
            for (i = 0; i < dlen; i++)
                assert(dest[i] == orig[i]);
            for (i = 0; i < p; i++)
                assert(dest[dlen + i] == src[i]);
            p += dlen;
        } else
            p = 0;
        for (i = p; i < dmax; i++)
            assert(dest[i] == '\0');
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
