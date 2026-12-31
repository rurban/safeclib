/* memcpy_s: dest and src at nondet offsets in one buffer; overlapping
   [dest, dest + dmax) and [src, src + slen) are rejected with ESOVRLP and
   dest cleared up to dmax, dest == src and disjoint ranges are copied, and
   nothing else written. */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "mem/memcpy_s.c"

int main(void) {
    uint8_t buf[4];
    uint8_t orig[4];
    size_t doff = NONDET_UINT(2);
    size_t soff = NONDET_UINT(1);
    rsize_t dmax = NONDET_UINT(2);
    rsize_t slen = NONDET_UINT(2);
    size_t i;
    int overlap;
    errno_t rc;

    NONDET_ARRAY(buf, {1, 2, 3, 4});
    ASSUME(doff <= sizeof(buf) && soff <= sizeof(buf));
    ASSUME(dmax > 0 && dmax <= sizeof(buf) - doff);
    ASSUME(slen > 0 && slen <= dmax && slen <= sizeof(buf) - soff);
    memcpy(orig, buf, sizeof(buf));
    overlap = doff != soff && doff < soff + slen && soff < doff + dmax;

    rc = memcpy_s(buf + doff, dmax, buf + soff, slen);

    assert(rc == (overlap ? ESOVRLP : EOK));
    for (i = 0; i < sizeof(buf); i++) {
        if (i >= doff && i < doff + (overlap ? dmax : slen))
            assert(buf[i] == (overlap ? 0 : orig[soff + i - doff]));
        else
            assert(buf[i] == orig[i]);
    }
    return 0;
}
