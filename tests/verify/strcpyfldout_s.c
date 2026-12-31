/* strcpyfldout_s: any src field of slen <= sizeof src, dmax <= sizeof
   dest; the field copied up to dmax - 1 and terminated with the nulled
   slack, the clearing on errors, and nothing written past dmax.
   SPDX-License-Identifier: MIT */
/* as in the separately compiled library, the object size of dest is
   unknown in the function, else the errors clear the whole object */
#undef __builtin_object_size
#define __builtin_object_size(p, t) ((__SIZE_TYPE__) - 1)
#include "verify.h"
#include "extstr/strcpyfldout_s.c"

int main(void) {
    char dest[4];
    char src[4];
    char orig[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(3);
    size_t i, len;
    errno_t rc;

    NONDET_ARRAY(dest, "xyz");
    NONDET_ARRAY(src, {'a', 0, 'b', 'c'});
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));
    memcpy(orig, dest, sizeof(dest));

    rc = strcpyfldout_s(dest, dmax, src, slen);

    if (slen == 0 || dmax == 0) {
        assert(rc == (slen ? ESZEROL : EOK));
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
        return 0;
    }
    if (slen > dmax) {
        /* dest is nulled up to its old string length */
        assert(rc == ESNOSPC);
        for (len = 0; len < dmax && orig[len]; len++)
            ;
        assert(dest[0] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < len; i++)
            assert(dest[i] == '\0');
#else
        len = 1;
#endif
        for (i = len; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
        return 0;
    }
    assert(rc == EOK);
    for (i = 0; i < slen && i < dmax - 1; i++)
        assert(dest[i] == src[i]);
    for (; i < dmax; i++)
        assert(dest[i] == '\0');
    for (; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
