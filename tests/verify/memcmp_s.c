/* memcmp_s: nondet dest, src, NULL pointers, dest == src, dmax <= 4 or beyond
   RSIZE_MAX_MEM, slen <= 4 or beyond; the sign of the first difference, the
   errors with *diff -1. */
#include "verify.h"
#include "extmem/memcmp_s.c"

int main(void) {
    uint8_t dest[4];
    uint8_t src[4];
    int diff = 7, exp = 0;
    int sel = NONDET_INT(1);
    const uint8_t *dp = NONDET_BOOL(1) ? dest : NULL;
    const uint8_t *sp = sel == 0 ? NULL : sel == 1 ? src : dest;
    int *diffp = NONDET_BOOL(1) ? &diff : NULL;
    rsize_t dlen = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, {1, 2, 3, 4});
    NONDET_ARRAY(src, {1, 2, 4, 4});
    ASSUME(dlen <= 4 || dlen > RSIZE_MAX_MEM);
    ASSUME(slen <= 4 || slen > RSIZE_MAX_MEM);

    rc = memcmp_s(dp, dlen, sp, slen, diffp);

    if (!diffp) {
        assert(rc == ESNULLP);
        assert(diff == 7);
    } else if (!dp || !sp) {
        assert(rc == ESNULLP);
        assert(diff == -1);
    } else if (dlen == 0 || slen == 0) {
        assert(rc == (dlen > RSIZE_MAX_MEM ? ESLEMAX : ESZEROL));
        assert(diff == -1);
    } else if (dlen > RSIZE_MAX_MEM || slen > RSIZE_MAX_MEM) {
        assert(rc == ESLEMAX);
        assert(diff == -1);
    } else if (slen > dlen) {
        assert(rc == ESNOSPC);
        assert(diff == -1);
    } else {
        assert(rc == EOK);
        for (i = 0; i < slen; i++) {
            if (dp[i] != sp[i]) {
                exp = dp[i] < sp[i] ? -1 : 1;
                break;
            }
        }
        assert(diff == exp);
    }
    return 0;
}
