/* memmove_s: nondet dest, src, NULL pointers, dmax <= sizeof dest or beyond
   RSIZE_MAX_MEM, any slen; the copy, the errors with the clearing of dest,
   and nothing else written. The src NULL and slen > dmax errors clear
   BOS(dest) bytes when the object size of dest is known in memmove_s (as
   with esbmc), else dmax bytes. */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "mem/memmove_s.c"

int main(void) {
    uint8_t dest[4];
    uint8_t src[4];
    uint8_t orig[4];
    uint8_t *dp = NONDET_BOOL(1) ? dest : NULL;
    const uint8_t *sp = NONDET_BOOL(1) ? src : NULL;
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(3);
    size_t i, written = 0, cleared = 0;
    errno_t rc;

    NONDET_ARRAY(dest, {1, 2, 3, 4});
    NONDET_ARRAY(src, {5, 6, 7, 8});
    ASSUME(dmax <= sizeof(dest) || dmax > RSIZE_MAX_MEM);
    /* src is read only when slen <= dmax */
    ASSUME(slen <= sizeof(src) || slen > dmax);
    memcpy(orig, dest, sizeof(dest));

    rc = memmove_s(dp, dmax, sp, slen);

    if (slen == 0) {
        assert(rc == EOK);
    } else if (!dp) {
        assert(rc == ESNULLP);
    } else if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (dmax > RSIZE_MAX_MEM) {
        assert(rc == ESLEMAX);
    } else if (!sp || slen > dmax) {
        assert(rc == (!sp                    ? ESNULLP
                      : slen > RSIZE_MAX_MEM ? ESLEMAX
                                             : ESNOSPC));
        for (i = 0; i < dmax; i++)
            assert(dest[i] == 0);
        written = dmax;
        cleared = 1;
    } else {
        assert(rc == EOK);
        for (i = 0; i < slen; i++)
            assert(dest[i] == src[i]);
        written = slen;
    }
    for (i = written; i < sizeof(dest); i++)
        assert(dest[i] == orig[i] || (cleared && dest[i] == 0));
    return 0;
}
