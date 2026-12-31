/* strcasecmp_s: unterminated dest and src of sizeof dest >= dmax; the
   result is the difference of the first differing uppercased chars within
   dmax, or 0.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strcasecmp_s.c"

static int upper(char c) {
    unsigned char u = (unsigned char)c;
    return u >= 'a' && u <= 'z' ? u - 'a' + 'A' : u;
}

int main(void) {
    char dest[4];
    char src[4];
    rsize_t dmax = NONDET_UINT(4);
    int result = -1;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, "aBc");
    NONDET_ARRAY(src, "AbD");
    ASSUME(dmax <= sizeof(dest));

    rc = strcasecmp_s(dest, dmax, src, &result);

    if (dmax == 0) {
        assert(rc == ESZEROL && result == 0);
    } else {
        for (i = 0;
             i < dmax && dest[i] && src[i] && upper(dest[i]) == upper(src[i]);
             i++)
            ;
        assert(rc == EOK);
        assert(result == (i < dmax ? upper(dest[i]) - upper(src[i]) : 0));
    }
    return 0;
}
