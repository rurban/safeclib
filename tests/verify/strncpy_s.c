/* strncpy_s: any src, dmax <= sizeof dest, slen <= sizeof src; the
   result, the clearing on errors and of the slack, and nothing written
   past dmax. */
#include "verify.h"
#include "str/strncpy_s.c"

int main(void) {
    char dest[4];
    char src[4];
    char orig[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    size_t n, i;
    errno_t rc;

    NONDET_ARRAY(dest, "xyz");
    NONDET_ARRAY(src, "abcd");
    /* src may be unterminated: it is not read past slen <= sizeof(src) */
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));
    memcpy(orig, dest, sizeof(dest));

    rc = strncpy_s(dest, dmax, src, slen);

    for (n = 0; n < slen && src[n]; n++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (n < dmax) {
        assert(rc == EOK);
        for (i = 0; i < n; i++)
            assert(dest[i] == src[i]);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = n; i < dmax; i++)
            assert(dest[i] == '\0');
#else
        assert(dest[n] == '\0');
#endif
    } else {
        assert(rc == ESNOSPC);
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
