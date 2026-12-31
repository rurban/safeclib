/* memmove_s: dest and src at nondet offsets in one buffer, overlapping or
   not; the result as if copied through a temporary array, and nothing else
   written. */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "mem/memmove_s.c"

int main(void) {
    uint8_t buf[5];
    uint8_t orig[5];
    size_t doff = NONDET_UINT(1);
    size_t soff = NONDET_UINT(0);
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(3);
    size_t i;
    errno_t rc;

    NONDET_ARRAY(buf, {1, 2, 3, 4, 5});
    ASSUME(doff <= sizeof(buf) && soff <= sizeof(buf));
    ASSUME(dmax > 0 && dmax <= sizeof(buf) - doff);
    ASSUME(slen > 0 && slen <= dmax && slen <= sizeof(buf) - soff);
    memcpy(orig, buf, sizeof(buf));

    rc = memmove_s(buf + doff, dmax, buf + soff, slen);

    assert(rc == EOK);
    for (i = 0; i < sizeof(buf); i++) {
        if (i >= doff && i < doff + slen)
            assert(buf[i] == orig[soff + i - doff]);
        else
            assert(buf[i] == orig[i]);
    }
    return 0;
}
