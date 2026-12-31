/* u8icmp_s: any dest bytes (unterminated within dmax too), dmax <= sizeof
   dest, any terminated src; dest is not read past dmax, the result is the
   difference of the first differing bytes within dmax. */
#include "verify.h"
#include "extu8/u8icmp_s.c"

int main(void) {
    char8_t dest[4];
    char8_t src[4];
    rsize_t dmax = NONDET_UINT(4);
    int result;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, {'a', '\xc3', '\xa4', 'b'});
    NONDET_ARRAY(src, "a\xc3\xa4");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(src[3] == '\0'); /* src is a string */

    rc = u8icmp_s(dest, dmax, src, &result);

    if (dmax == 0) {
        assert(rc == ESZEROL);
        assert(result == 0);
        return 0;
    }
    assert(rc == EOK);
    for (i = 0; i < dmax && dest[i] && dest[i] == src[i]; i++)
        ;
    assert(result == (i < dmax ? (int)dest[i] - (int)src[i] : 0));
    return 0;
}
