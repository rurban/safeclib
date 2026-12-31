/* strspn_s: any dest and src, dmax <= sizeof dest, slen <= sizeof src; the
   length of the prefix of dest with only chars of src.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strspn_s.c"

int main(void) {
    char dest[4];
    char src[3];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    rsize_t count = 42;
    size_t i, j, model = 0;
    errno_t rc;

    NONDET_ARRAY(dest, "abc");
    NONDET_ARRAY(src, "ba");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));

    rc = strspn_s(dest, dmax, src, slen, &count);

    for (i = 0; i < dmax && dest[i]; i++) {
        for (j = 0; j < slen && src[j]; j++)
            if (src[j] == dest[i])
                break;
        if (j == slen || !src[j])
            break;
        model++;
    }
    if (dmax == 0 || slen == 0) {
        assert(rc == ESZEROL);
        assert(count == 0);
    } else {
        assert(rc == EOK);
        assert(count == model);
    }
    return 0;
}
