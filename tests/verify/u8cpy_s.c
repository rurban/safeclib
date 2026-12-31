/* u8cpy_s: any src bytes (valid and invalid UTF-8), dmax <= sizeof dest;
   the result, EILSEQ on illegal sequences, the clearing on errors, and
   nothing written past dmax. */
#include "verify.h"
#include "verify_u8a.h"
#include "extu8/u8cpy_s.c"

int main(void) {
    char8_t dest[4];
    char8_t src[4];
    char8_t orig[4];
    rsize_t dmax = NONDET_UINT(4);
    size_t p, i;
    errno_t rc, expect;

    NONDET_ARRAY(dest, "xyz");
    NONDET_ARRAY(src, "\xc3\xa4"
                      "a");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(src[3] == '\0'); /* src is a string */
    memcpy(orig, dest, sizeof(dest));

    rc = u8cpy_s(dest, dmax, src);

    for (p = 0;;) {
        int len;
        if (p >= dmax) {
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
            for (i = 0; i < p; i++)
                assert(dest[i] == src[i]);
        } else
            p = 0;
        for (i = p; i < dmax; i++)
            assert(dest[i] == '\0');
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
