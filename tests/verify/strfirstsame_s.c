/* strfirstsame_s: unterminated dest and src of sizeof dest >= dmax; the
   index of the first equal char before a NUL in either within dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strfirstsame_s.c"

int main(void) {
    char dest[4];
    char src[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t idx = 9;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, "abcd");
    NONDET_ARRAY(src, "xyca");
    ASSUME(dmax <= sizeof(dest));

    rc = strfirstsame_s(dest, dmax, src, &idx);

    if (dmax == 0) {
        assert(rc == ESZEROL && idx == 0);
        return 0;
    }
    for (i = 0; i < dmax && dest[i] && src[i] && dest[i] != src[i]; i++)
        ;
    if (i < dmax && dest[i] && src[i])
        assert(rc == EOK && idx == i);
    else
        assert(rc == ESNOTFND && idx == 0);
    return 0;
}
