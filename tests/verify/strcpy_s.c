/* strcpy_s: any src, dmax <= sizeof dest; the result, the clearing on
   errors, and nothing written past dmax. */
#include "verify.h"
#include "str/strcpy_s.c"

int main(void) {
    char dest[4];
    char src[4];
    char orig[4];
    rsize_t dmax = NONDET_UINT(3);
    size_t len, i;
    errno_t rc;

    NONDET_ARRAY(dest, "xyz");
    NONDET_ARRAY(src, "ab");
    /* src may be unterminated: it is not read past dmax <= sizeof(src) */
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = strcpy_s(dest, dmax, src);

    for (len = 0; len < sizeof(src) && src[len]; len++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (len < dmax) {
        assert(rc == EOK);
        for (i = 0; i <= len; i++)
            assert(dest[i] == src[i]);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (; i < dmax; i++)
            assert(dest[i] == '\0');
#endif
    } else {
        assert(rc == ESNOSPC);
        assert(dest[0] == '\0');
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
