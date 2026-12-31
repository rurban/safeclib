/* memset32_s: nondet dest, NULL, dmax in bytes <= sizeof dest (also not a
   multiple of 4) or beyond RSIZE_MAX_MEM, any n in uint32_t's and value; n
   elements set, or dmax / 4 on n > dmax / 4, and nothing else written. */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "extmem/memset32_s.c"

int main(void) {
    uint32_t dest[3];
    uint32_t orig[3];
    uint32_t *dp = NONDET_BOOL(1) ? dest : NULL;
    rsize_t dmax = NONDET_UINT(sizeof(dest));
    rsize_t n = NONDET_UINT(2);
    uint32_t value = (uint32_t)NONDET_UINT(0xabcdef01);
    size_t i, cnt = 0;
    errno_t rc;

    NONDET_ARRAY(dest, {1, 2, 3});
    ASSUME(dmax <= sizeof(dest) || dmax > RSIZE_MAX_MEM);
    memcpy(orig, dest, sizeof(dest));

    rc = memset32_s(dp, dmax, value, n);

    if (!dp) {
        assert(rc == ESNULLP);
    } else if (n == 0) {
        assert(rc == EOK);
    } else if (dmax > RSIZE_MAX_MEM) {
        assert(rc == ESLEMAX);
    } else if (n > dmax / 4) {
        assert(rc == (n > RSIZE_MAX_MEM32 ? ESLEMAX : ESNOSPC));
        cnt = dmax / 4;
    } else {
        assert(rc == EOK);
        cnt = n;
    }
    for (i = 0; i < 3; i++)
        assert(dest[i] == (i < cnt ? value : orig[i]));
    return 0;
}
