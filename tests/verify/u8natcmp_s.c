/* u8natcmp_s and u8natfccmp_s: any dest bytes (unterminated within dmax
   too, spaces and digits), dmax <= sizeof dest, any terminated src; dest
   is not read past dmax, dest equals its first dmax bytes (reflexive), and
   the result sign is antisymmetric for a terminated dest. */
#include "verify.h"
#include "extu8/u8natcmp_s.c"

int main(void) {
    char8_t dest[3];
    char8_t copy[4];
    char8_t src[3];
    rsize_t dmax = NONDET_UINT(3);
    bool fold = NONDET_BOOL(false);
    int result, result2;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, {' ', '1', '0'});
    NONDET_ARRAY(src, " 9");
    ASSUME(dmax >= 1 && dmax <= sizeof(dest));
    ASSUME(src[2] == '\0'); /* src is a string */
    for (i = 0; i < sizeof(copy); i++)
        copy[i] = i < dmax ? dest[i] : '\0';

    rc = fold ? u8natfccmp_s(dest, dmax, copy, &result)
              : u8natcmp_s(dest, dmax, copy, &result);
    assert(rc == EOK);
    assert(result == 0);

    rc = fold ? u8natfccmp_s(dest, dmax, src, &result)
              : u8natcmp_s(dest, dmax, src, &result);
    assert(rc == EOK);
    if (!dest[dmax - 1]) {
        rc = fold ? u8natfccmp_s(src, sizeof(src), dest, &result2)
                  : u8natcmp_s(src, sizeof(src), dest, &result2);
        assert(rc == EOK);
        assert((result > 0) == (result2 < 0));
        assert((result < 0) == (result2 > 0));
    }
    return 0;
}
