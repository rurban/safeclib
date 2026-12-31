/* strpbrk_s: any dest and src, dmax <= sizeof dest, slen <= sizeof src; the
   first char of dest that is in src.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strpbrk_s.c"

int main(void) {
    char dest[4];
    char src[3];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    char *first = dest;
    char *model = NULL;
    size_t i, j;
    errno_t rc;

    NONDET_ARRAY(dest, "abc");
    NONDET_ARRAY(src, "xc");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));

    rc = strpbrk_s(dest, dmax, src, slen, &first);

    for (i = 0; !model && i < dmax && dest[i]; i++)
        for (j = 0; j < slen && src[j]; j++)
            if (src[j] == dest[i]) {
                model = dest + i;
                break;
            }
    if (dmax == 0 || slen == 0) {
        assert(rc == ESZEROL);
        assert(first == NULL);
    } else {
        assert(rc == (model ? EOK : ESNOTFND));
        assert(first == model);
    }
    return 0;
}
