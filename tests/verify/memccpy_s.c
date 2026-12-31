/* memccpy_s: nondet dest, src, c, NULL pointers, dmax <= sizeof dest or
   beyond RSIZE_MAX_MEM, any n; the copy up to and including c with the rest
   up to n cleared, the truncation with a NUL at dest[n], the errors with the
   clearing of dest, and nothing else written. The src NULL and n > dmax
   errors clear BOS(dest) bytes when the object size of dest is known in
   memccpy_s (as with esbmc), else dmax bytes. */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "extmem/memccpy_s.c"

int main(void) {
    uint8_t dest[3];
    uint8_t src[3];
    uint8_t orig[3];
    uint8_t *dp = NONDET_BOOL(1) ? dest : NULL;
    const uint8_t *sp = NONDET_BOOL(1) ? src : NULL;
    rsize_t dmax = NONDET_UINT(3);
    rsize_t n = NONDET_UINT(3);
    int c = NONDET_INT(6);
    size_t i, found, written = 0, cleared = 0;
    errno_t rc;

    NONDET_ARRAY(dest, {1, 2, 3});
    NONDET_ARRAY(src, {5, 6, 7});
    ASSUME(dmax <= sizeof(dest) || dmax > RSIZE_MAX_MEM);
    /* src is read only when n <= dmax */
    ASSUME(n <= sizeof(src) || n > dmax);
    memcpy(orig, dest, sizeof(dest));

    rc = memccpy_s(dp, dmax, sp, c, n);

    if (!dp) {
        assert(rc == ESNULLP);
    } else if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (dmax > RSIZE_MAX_MEM) {
        assert(rc == ESLEMAX);
    } else if (n == 0) {
        assert(rc == EOK);
        assert(dest[0] == 0);
        written = 1;
    } else if (!sp || n > dmax) {
        assert(rc == (!sp ? ESNULLP : n > RSIZE_MAX_MEM ? ESLEMAX : ESNOSPC));
        for (i = 0; i < dmax; i++)
            assert(dest[i] == 0);
        written = dmax;
        cleared = 1;
    } else {
        for (found = 0; found < n && src[found] != (uint8_t)c; found++)
            ;
        if (found < n) {
            assert(rc == EOK);
            for (i = 0; i <= found; i++)
                assert(dest[i] == src[i]);
#ifdef SAFECLIB_STR_NULL_SLACK
            for (; i < n; i++)
                assert(dest[i] == 0);
            written = n;
#else
            written = found + 1;
#endif
        } else if (n < dmax) {
            assert(rc == EOK);
            for (i = 0; i < n; i++)
                assert(dest[i] == src[i]);
            assert(dest[n] == 0);
            written = n + 1;
        } else {
            assert(rc == ESNOSPC);
            for (i = 0; i < dmax; i++)
                assert(dest[i] == 0);
            written = dmax;
        }
    }
    for (i = written; i < sizeof(dest); i++)
        assert(dest[i] == orig[i] || (cleared && dest[i] == 0));
    return 0;
}
