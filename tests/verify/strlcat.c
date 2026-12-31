/* strlcat: any dest, a terminated src, dsize <= sizeof dest; src appended
   and truncated to dsize - 1 chars in total, nothing appended to an
   unterminated dest, the length tried returned, nothing else written.
   safeclib's strlcat is checked even when the libc provides its own.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strlcat.c"

int main(void) {
    char dest[4];
    char src[4];
    char orig[4];
    size_t dsize = NONDET_UINT(4);
    size_t dlen, len, n, i, ret;

    NONDET_ARRAY(dest, "x");
    NONDET_ARRAY(src, "abc");
    ASSUME(dsize <= sizeof(dest));
    ASSUME(src[sizeof(src) - 1] == '\0');
    memcpy(orig, dest, sizeof(dest));

    ret = strlcat(dest, src, dsize);

    for (dlen = 0; dlen < dsize && orig[dlen]; dlen++)
        ;
    for (len = 0; src[len]; len++)
        ;
    assert(ret == dlen + len);
    n = dlen;
    if (dlen < dsize) {
        n = len < dsize - dlen - 1 ? len : dsize - dlen - 1;
        for (i = 0; i < n; i++)
            assert(dest[dlen + i] == src[i]);
        assert(dest[dlen + n] == '\0');
        n += dlen + 1;
    }
    for (i = 0; i < sizeof(dest); i++)
        if (i < dlen || i >= n)
            assert(dest[i] == orig[i]);
    return 0;
}
