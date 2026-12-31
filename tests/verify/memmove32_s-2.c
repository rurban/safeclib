/* memmove32_s: dest and src at nondet uint32_t offsets in one buffer; the
   result as if copied through a temporary array, and nothing else written. */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "extmem/memmove32_s.c"

int main(void) {
    uint32_t buf[3];
    uint32_t orig[3];
    size_t doff = NONDET_UINT(1);
    size_t soff = NONDET_UINT(0);
    rsize_t dmax = NONDET_UINT(7);
    rsize_t slen = NONDET_UINT(1);
    const uint8_t *b8 = (const uint8_t *)buf;
    const uint8_t *o8 = (const uint8_t *)orig;
    size_t i, d0, s0, end;
    int overlap;
    errno_t rc;

    NONDET_ARRAY(buf, {0x10203, 6, 0xffffffff});
    ASSUME(doff <= 3 && soff <= 3);
    ASSUME(dmax > 0 && dmax <= (3 - doff) * 4);
    ASSUME(slen > 0 && slen <= dmax / 4 && slen <= 3 - soff);
    memcpy(orig, buf, sizeof(buf));
    overlap = 0; /* allowed */

    rc = memmove32_s(buf + doff, dmax, buf + soff, slen);

    assert(rc == (overlap ? ESOVRLP : EOK));
    d0 = doff * 4;
    s0 = soff * 4;
    end = d0 + (overlap ? dmax : slen * 4);
    for (i = 0; i < sizeof(buf); i++) {
        if (i >= d0 && i < end)
            assert(b8[i] == (overlap ? 0 : o8[s0 + i - d0]));
        else
            assert(b8[i] == o8[i]);
    }
    return 0;
}
