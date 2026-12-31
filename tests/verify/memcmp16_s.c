/* memcmp16_s: nondet dest, src, NULL pointers, dest == src, dlen <= 3 or beyond
   RSIZE_MAX_MEM16, slen <= 3 or beyond; the difference of the first differing
   uint16_t, the errors with *diff -1. */
#include "verify.h"
#include "extmem/memcmp16_s.c"

int main(void) {
    uint16_t dest[3];
    uint16_t src[3];
    int diff = 7, exp = 0;
    int sel = NONDET_INT(1);
    const uint16_t *dp = NONDET_BOOL(1) ? dest : NULL;
    const uint16_t *sp = sel == 0 ? NULL : sel == 1 ? src : dest;
    int *diffp = NONDET_BOOL(1) ? &diff : NULL;
    rsize_t dlen = NONDET_UINT(3);
    rsize_t slen = NONDET_UINT(2);
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, {1, 2, 0x8000});
    NONDET_ARRAY(src, {1, 3, 0x8000});
    ASSUME(dlen <= 3 || dlen > RSIZE_MAX_MEM16);
    ASSUME(slen <= 3 || slen > RSIZE_MAX_MEM16);

    rc = memcmp16_s(dp, dlen, sp, slen, diffp);

    if (!diffp) {
        assert(rc == ESNULLP);
        assert(diff == 7);
    } else if (!dp || !sp) {
        assert(rc == ESNULLP);
        assert(diff == -1);
    } else if (dlen == 0 || slen == 0) {
        assert(rc == (dlen > RSIZE_MAX_MEM16 ? ESLEMAX : ESZEROL));
        assert(diff == -1);
    } else if (dlen > RSIZE_MAX_MEM16 || slen > RSIZE_MAX_MEM16) {
        assert(rc == ESLEMAX);
        assert(diff == -1);
    } else if (slen > dlen) {
        assert(rc == ESNOSPC);
        assert(diff == -1);
    } else {
        assert(rc == EOK);
        for (i = 0; i < slen; i++) {
            if (dp[i] != sp[i]) {
                exp = (int)dp[i] - (int)sp[i];
                break;
            }
        }
        assert(diff == exp);
    }
    return 0;
}
