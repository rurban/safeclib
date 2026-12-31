/* memccpy_s: dest and src at nondet offsets in one buffer; overlapping
   [dest, dest + dmax) and [src, src + n), dest == src too, are rejected
   with ESOVRLP and dest cleared up to dmax, disjoint ranges are copied,
   and nothing else written. */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "extmem/memccpy_s.c"

int main(void) {
    uint8_t buf[3];
    uint8_t orig[3];
    size_t doff = NONDET_UINT(2);
    size_t soff = NONDET_UINT(0);
    rsize_t dmax = NONDET_UINT(1);
    rsize_t n = NONDET_UINT(1);
    int c = NONDET_INT(2);
    size_t i, found, cnt, zero;
    int overlap;
    errno_t rc;

    NONDET_ARRAY(buf, {1, 2, 3});
    ASSUME(doff <= sizeof(buf) && soff <= sizeof(buf));
    ASSUME(dmax > 0 && dmax <= sizeof(buf) - doff);
    ASSUME(n > 0 && n <= dmax && n <= sizeof(buf) - soff);
    memcpy(orig, buf, sizeof(buf));
    overlap = doff < soff + n && soff < doff + dmax;

    rc = memccpy_s(buf + doff, dmax, buf + soff, c, n);

    if (overlap) {
        assert(rc == ESOVRLP);
        cnt = 0;
        zero = dmax;
    } else {
        for (found = 0; found < n && orig[soff + found] != (uint8_t)c; found++)
            ;
        if (found < n) {
            assert(rc == EOK);
            cnt = found + 1;
#ifdef SAFECLIB_STR_NULL_SLACK
            zero = n;
#else
            zero = cnt;
#endif
        } else if (n < dmax) {
            assert(rc == EOK);
            cnt = n;
            zero = n + 1;
        } else {
            assert(rc == ESNOSPC);
            cnt = 0;
            zero = dmax;
        }
    }
    for (i = 0; i < sizeof(buf); i++) {
        if (i >= doff && i < doff + cnt)
            assert(buf[i] == orig[soff + i - doff]);
        else if (i >= doff && i < doff + zero)
            assert(buf[i] == 0);
        else
            assert(buf[i] == orig[i]);
    }
    return 0;
}
