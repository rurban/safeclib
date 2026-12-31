/* memset_s: nondet dest, NULL, dmax <= sizeof dest or beyond RSIZE_MAX_MEM,
   any n and value; n bytes set, or dmax bytes on n > dmax or value > 255,
   and nothing else written. */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "mem/memset_s.c"

int main(void) {
    uint8_t dest[4];
    uint8_t orig[4];
    uint8_t *dp = NONDET_BOOL(1) ? dest : NULL;
    rsize_t dmax = NONDET_UINT(4);
    rsize_t n = NONDET_UINT(3);
    int value = NONDET_INT(0x5a);
    size_t i, cnt = 0;
    errno_t rc;

    NONDET_ARRAY(dest, {1, 2, 3, 4});
    ASSUME(dmax <= sizeof(dest) || dmax > RSIZE_MAX_MEM);
    memcpy(orig, dest, sizeof(dest));

    rc = memset_s(dp, dmax, value, n);

    if (!dp) {
        assert(rc == ESNULLP);
    } else if (n == 0) {
        assert(rc == EOK);
    } else if (dmax > RSIZE_MAX_MEM) {
        assert(rc == ESLEMAX);
    } else if (value > 255 || n > dmax) {
        assert(rc == (value > 255 || n > RSIZE_MAX_MEM ? ESLEMAX : ESNOSPC));
        cnt = dmax;
    } else {
        assert(rc == EOK);
        cnt = n;
    }
    for (i = 0; i < sizeof(dest); i++)
        assert(dest[i] == (i < cnt ? (uint8_t)value : orig[i]));
    return 0;
}
