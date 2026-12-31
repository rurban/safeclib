/* strcmp_s: unterminated dest and src of sizeof dest >= dmax; the result is
   the difference of the first differing chars within dmax, or 0.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strcmp_s.c"

int main(void) {
    char dest[4];
    char src[4];
    rsize_t dmax = NONDET_UINT(4);
    int result = -1;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, "abc");
    NONDET_ARRAY(src, "abd");
    ASSUME(dmax <= sizeof(dest));

    rc = strcmp_s(dest, dmax, src, &result);

    if (dmax == 0) {
        assert(rc == ESZEROL && result == 0);
    } else {
        for (i = 0; i < dmax && dest[i] && src[i] && dest[i] == src[i]; i++)
            ;
        assert(rc == EOK);
        assert(result == (i < dmax ? dest[i] - src[i] : 0));
    }
    return 0;
}
