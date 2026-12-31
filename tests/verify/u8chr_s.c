/* u8chr_s: any dest bytes (unterminated within dmax too), dmax <= sizeof
   dest, any ch; dest is not read past dmax, the first (char8_t)ch up to
   the NUL is found, ESLEMAX for ch > 255. */
#include "verify.h"
#include "extu8/u8chr_s.c"

int main(void) {
    char8_t dest[4];
    rsize_t dmax = NONDET_UINT(4);
    int ch = NONDET_INT('c');
    char8_t *result;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, {'a', 'b', 'c', 'd'});
    ASSUME(dmax <= sizeof(dest));

    rc = u8chr_s(dest, dmax, ch, &result);

    if (dmax == 0) {
        assert(rc == ESZEROL);
        assert(result == NULL);
    } else if (ch > 255) {
        assert(rc == ESLEMAX);
        assert(result == NULL);
    } else {
        for (i = 0; i < dmax; i++)
            if (dest[i] == (char8_t)ch || !dest[i])
                break;
        if (i < dmax && dest[i] == (char8_t)ch) {
            assert(rc == EOK);
            assert(result == dest + i);
        } else {
            assert(rc == ESNOTFND);
            assert(result == NULL);
        }
    }
    return 0;
}
