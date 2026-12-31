/* strcspn_s: unterminated dest of dmax <= sizeof dest, unterminated src of
   slen <= sizeof src; the count of the dest prefix without a char of src.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strcspn_s.c"

int main(void) {
    char dest[4];
    char src[2];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    rsize_t count = 9;
    size_t i, k;
    errno_t rc;

    NONDET_ARRAY(dest, "abcd");
    NONDET_ARRAY(src, "dc");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));

    rc = strcspn_s(dest, dmax, src, slen, &count);

    if (dmax == 0 || slen == 0) {
        assert(rc == ESZEROL && count == 0);
        return 0;
    }
    assert(rc == EOK);
    for (i = 0; i < dmax && dest[i]; i++) {
        for (k = 0; k < slen && src[k]; k++)
            if (dest[i] == src[k])
                break;
        if (k < slen && src[k])
            break;
    }
    assert(count == i);
    return 0;
}
