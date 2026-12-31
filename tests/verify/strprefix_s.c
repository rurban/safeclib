/* strprefix_s: any dest, a terminated src, dmax <= sizeof dest; EOK iff the
   non-empty src matches the string dest, compared up to dmax chars.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strprefix_s.c"

int main(void) {
    char dest[4];
    char src[4];
    rsize_t dmax = NONDET_UINT(4);
    size_t dlen, slen, m;
    bool ok;
    errno_t rc;

    NONDET_ARRAY(dest, "abc");
    NONDET_ARRAY(src, "ab");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(src[sizeof(src) - 1] == '\0');

    rc = strprefix_s(dest, dmax, src);

    for (dlen = 0; dlen < dmax && dest[dlen]; dlen++)
        ;
    for (slen = 0; src[slen]; slen++)
        ;
    m = slen < dmax ? slen : dmax;
    ok = slen && m <= dlen && !memcmp(dest, src, m);
    if (dmax == 0)
        assert(rc == ESZEROL);
    else
        assert(rc == (ok ? EOK : ESNOTFND));
    return 0;
}
