/* stpncpy_s: unterminated src of slen <= sizeof src, dmax <= sizeof dest;
   the returned end pointer, the result, the clearing on errors, and nothing
   written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/stpncpy_s.c"

int main(void) {
    char dest[4];
    char src[3];
    char orig[4];
    rsize_t dmax = NONDET_UINT(3);
    rsize_t slen = NONDET_UINT(2);
    errno_t err = -1;
    char *ret;
    size_t len, i;

    NONDET_ARRAY(dest, "xyz");
    NONDET_ARRAY(src, "ab");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));
    memcpy(orig, dest, sizeof(dest));

    ret = stpncpy_s(dest, dmax, src, slen, &err);

    for (len = 0; len < slen && src[len]; len++)
        ;
    if (dmax == 0) {
        assert(err == ESZEROL && ret == NULL);
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    } else if (len < dmax) {
        assert(err == EOK);
        assert(ret == dest + len);
        for (i = 0; i < len; i++)
            assert(dest[i] == src[i]);
        assert(dest[len] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = len; i < dmax; i++)
            assert(dest[i] == '\0');
#endif
    } else {
        assert(err == ESNOSPC && ret == NULL);
        assert(dest[0] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
#endif
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
