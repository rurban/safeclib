/* u8coll_s: any dest bytes (unterminated within dmax too), dmax <= sizeof
   dest, any terminated src; dest is not read past dmax, and in the "C"
   locale the result sign is strcmp()'s on the bounded dest. strcoll()
   is modelled for the checker. */
#include "verify.h"
#include "extu8/u8coll_s.c"

#ifdef VERIFY_NONDET
/* the model checker has no strcoll(): the "C" locale one */
int strcoll(const char *s1, const char *s2) { return strcmp(s1, s2); }
#endif

int main(void) {
    char8_t dest[4];
    char8_t src[3];
    rsize_t dmax = NONDET_UINT(4);
    int result, expect = 0;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, {'a', 'b', 'c', 'd'});
    NONDET_ARRAY(src, "ab");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(src[2] == '\0'); /* src is a string */

    rc = u8coll_s(dest, dmax, src, &result);

    if (dmax == 0) {
        assert(rc == ESZEROL);
        return 0;
    }
    assert(rc == EOK);
    for (i = 0;; i++) {
        int d = i < dmax ? dest[i] : 0;
        if (d != src[i]) {
            expect = d < src[i] ? -1 : 1;
            break;
        }
        if (!d)
            break;
    }
    assert((result > 0) - (result < 0) == expect);
    return 0;
}
