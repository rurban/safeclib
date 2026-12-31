/* strcat_s: any dest and src, dmax <= sizeof dest; the result, the
   ESUNTERM/ESNOSPC errors with the clearing, and nothing written past
   dmax. */
#include "verify.h"
#include "str/strcat_s.c"

int main(void) {
    char dest[4];
    char src[4];
    char orig[4];
    rsize_t dmax = NONDET_UINT(4);
    size_t dlen, slen, i;
    errno_t rc;

    NONDET_ARRAY(dest, "a");
    NONDET_ARRAY(src, "bc");
    /* src may be unterminated: it is not read past dmax <= sizeof(src) */
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = strcat_s(dest, dmax, src);

    for (dlen = 0; dlen < dmax && orig[dlen]; dlen++)
        ;
    for (slen = 0; slen < sizeof(src) && src[slen]; slen++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (dlen == dmax) {
        assert(rc == ESUNTERM);
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
    } else if (slen < sizeof(src) && dlen + slen < dmax) {
        assert(rc == EOK);
        for (i = 0; i < dlen; i++)
            assert(dest[i] == orig[i]);
        for (i = 0; i <= slen; i++)
            assert(dest[dlen + i] == src[i]);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = dlen + slen; i < dmax; i++)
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
