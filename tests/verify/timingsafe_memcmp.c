/* timingsafe_memcmp: nondet b1, b2, NULL pointers, b1 == b2, n <= sizeof or
   beyond RSIZE_MAX_MEM; the sign of the first difference, -ESNULLP and
   -ESLEMAX. */
#include "verify.h"
#include "extmem/timingsafe_memcmp.c"

int main(void) {
    uint8_t b1[4];
    uint8_t b2[4];
    int sel = NONDET_INT(1);
    const uint8_t *p1 = NONDET_BOOL(1) ? b1 : NULL;
    const uint8_t *p2 = sel == 0 ? NULL : sel == 1 ? b2 : b1;
    size_t n = NONDET_UINT(4);
    size_t i;
    int rc, exp = 0;

    NONDET_ARRAY(b1, {1, 2, 3, 4});
    NONDET_ARRAY(b2, {1, 2, 4, 3});
    ASSUME(n <= sizeof(b1) || n > RSIZE_MAX_MEM);

    rc = timingsafe_memcmp(p1, p2, n);

    if (!p1 || !p2) {
        assert(rc == -ESNULLP);
    } else if (n > RSIZE_MAX_MEM) {
        assert(rc == -ESLEMAX);
    } else {
        for (i = 0; i < n; i++) {
            if (p1[i] != p2[i]) {
                exp = p1[i] < p2[i] ? -1 : 1;
                break;
            }
        }
        assert(rc == exp);
    }
    return 0;
}
