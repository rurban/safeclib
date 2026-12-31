/* memchr_s: nondet dest, ch, NULL pointers, dmax <= sizeof dest or beyond
   RSIZE_MAX_MEM; the first ch in dest[0, dmax) as unsigned char, ESNOTFND,
   the errors with *resultp NULL. */
#include "verify.h"
#include "extmem/memchr_s.c"

int main(void) {
    uint8_t dest[4];
    void *result = dest + 1;
    const uint8_t *dp = NONDET_BOOL(1) ? dest : NULL;
    void **resultp = NONDET_BOOL(1) ? &result : NULL;
    rsize_t dmax = NONDET_UINT(4);
    int ch = NONDET_INT(3);
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, {1, 2, 3, 3});
    ASSUME(dmax <= sizeof(dest) || dmax > RSIZE_MAX_MEM);

    rc = memchr_s(dp, dmax, ch, resultp);

    if (!resultp) {
        assert(rc == ESNULLP);
        assert(result == dest + 1);
    } else if (!dp || dmax == 0 || dmax > RSIZE_MAX_MEM || ch > 255) {
        assert(rc == (!dp ? ESNULLP : dmax == 0 ? ESZEROL : ESLEMAX));
        assert(result == NULL);
    } else {
        for (i = 0; i < dmax && dest[i] != (uint8_t)ch; i++)
            ;
        if (i < dmax) {
            assert(rc == EOK);
            assert(result == dest + i);
        } else {
            assert(rc == ESNOTFND);
            assert(result == NULL);
        }
    }
    return 0;
}
