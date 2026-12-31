/* strlcpy: any dest, a terminated src, dsize <= sizeof dest; src copied and
   truncated to dsize - 1 chars, terminated, strlen(src) returned, nothing
   written past the copy. safeclib's strlcpy is checked even when the libc
   provides its own.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strlcpy.c"

int main(void) {
    char dest[4];
    char src[5];
    char orig[4];
    size_t dsize = NONDET_UINT(3);
    size_t len, n, i, ret;

    NONDET_ARRAY(dest, "xyz");
    NONDET_ARRAY(src, "abcd");
    ASSUME(dsize <= sizeof(dest));
    ASSUME(src[sizeof(src) - 1] == '\0');
    memcpy(orig, dest, sizeof(dest));

    ret = strlcpy(dest, src, dsize);

    for (len = 0; src[len]; len++)
        ;
    assert(ret == len);
    n = 0;
    if (dsize) {
        n = len < dsize - 1 ? len : dsize - 1;
        for (i = 0; i < n; i++)
            assert(dest[i] == src[i]);
        assert(dest[n] == '\0');
        n++;
    }
    for (i = n; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
