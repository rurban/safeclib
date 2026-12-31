/* memmove16_s: nondet dest, src, NULL pointers, dmax in bytes <= sizeof dest
   (also not a multiple of 2) or beyond RSIZE_MAX_MEM, any slen in uint16_t's;
   the copy, the errors with the clearing of dmax bytes, and nothing else
   written. The src NULL error clears BOS(dest) bytes when the object size
   of dest is known in memmove16_s (as with esbmc), else dmax bytes. */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "extmem/memmove16_s.c"

int main(void) {
    uint16_t dest[3];
    uint16_t src[3];
    uint16_t orig[3];
    uint16_t *dp = NONDET_BOOL(1) ? dest : NULL;
    const uint16_t *sp = NONDET_BOOL(1) ? src : NULL;
    rsize_t dmax = NONDET_UINT(5);
    rsize_t slen = NONDET_UINT(2);
    const uint8_t *d8 = (const uint8_t *)dest;
    const uint8_t *o8 = (const uint8_t *)orig;
    size_t i, written = 0, cleared = 0;
    errno_t rc;

    NONDET_ARRAY(dest, {1, 2, 3});
    NONDET_ARRAY(src, {0x105, 6, 0xffff, 8});
    ASSUME(dmax <= sizeof(dest) || dmax > RSIZE_MAX_MEM);
    /* src is read only when slen <= dmax / 2 */
    ASSUME(slen <= 3 || slen > dmax / 2);
    memcpy(orig, dest, sizeof(dest));

    rc = memmove16_s(dp, dmax, sp, slen);

    if (slen == 0) {
        assert(rc == EOK);
    } else if (!dp) {
        assert(rc == ESNULLP);
    } else if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (dmax > RSIZE_MAX_MEM) {
        assert(rc == ESLEMAX);
    } else if (!sp || slen > dmax / 2) {
        assert(rc == (!sp                      ? ESNULLP
                      : slen > RSIZE_MAX_MEM16 ? ESLEMAX
                                               : ESNOSPC));
        for (i = 0; i < dmax; i++)
            assert(d8[i] == 0);
        written = dmax;
        cleared = !sp;
    } else {
        assert(rc == EOK);
        for (i = 0; i < slen; i++)
            assert(dest[i] == src[i]);
        written = slen * 2;
    }
    for (i = written; i < sizeof(dest); i++)
        assert(d8[i] == o8[i] || (cleared && d8[i] == 0));
    return 0;
}
