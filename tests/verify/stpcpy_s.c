/* stpcpy_s: any src, dmax <= sizeof dest; the returned end pointer, the
   result, the clearing on errors, and nothing written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/stpcpy_s.c"

int main(void) {
    char dest[4];
    char src[4];
    char orig[4];
    rsize_t dmax = NONDET_UINT(3);
    errno_t err = -1;
    char *ret;
    size_t len, i;

    NONDET_ARRAY(dest, "xyz");
    NONDET_ARRAY(src, "ab");
    /* src may be unterminated: it is not read past dmax <= sizeof(src) */
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    ret = stpcpy_s(dest, dmax, src, &err);

    for (len = 0; len < sizeof(src) && src[len]; len++)
        ;
    if (dmax == 0) {
        assert(err == ESZEROL && ret == NULL);
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    } else if (len < dmax) {
        assert(err == EOK);
        assert(ret == dest + len);
        for (i = 0; i <= len; i++)
            assert(dest[i] == src[i]);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (; i < dmax; i++)
            assert(dest[i] == '\0');
#endif
    } else {
        /* with the known size of src, an unterminated src may be detected */
        assert(err == ESNOSPC || (err == ESUNTERM && len == sizeof(src)));
        assert(ret == NULL);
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
