/* strncat_s: any dest and src, dmax <= sizeof dest, slen <= sizeof src;
   the result, the slen == 0 special case, the errors with the clearing,
   and nothing written past dmax. */
#include "verify.h"
#include "str/strncat_s.c"

int main(void) {
    char dest[4];
    char src[4];
    char orig[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    size_t dlen, n, i;
    errno_t rc;

    NONDET_ARRAY(dest, "a");
    NONDET_ARRAY(src, "bcd");
    /* src may be unterminated: it is not read past slen <= sizeof(src) */
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));
    memcpy(orig, dest, sizeof(dest));

    rc = strncat_s(dest, dmax, src, slen);

    for (dlen = 0; dlen < dmax && orig[dlen]; dlen++)
        ;
    for (n = 0; n < slen && src[n]; n++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (dlen == dmax) {
        assert(rc == (slen ? ESUNTERM : ESZEROL));
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
    } else if (dlen + n < dmax) {
        assert(rc == EOK);
        for (i = 0; i < dlen; i++)
            assert(dest[i] == orig[i]);
        for (i = 0; i < n; i++)
            assert(dest[dlen + i] == src[i]);
        assert(dest[dlen + n] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = dlen + n; i < dmax; i++)
            assert(dest[i] == '\0');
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
