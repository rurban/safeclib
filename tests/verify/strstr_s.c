/* strstr_s: any dest and src, dmax <= sizeof dest, slen <= sizeof src; the
   first match of the slen-bounded src in the dmax-bounded string dest.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strstr_s.c"

int main(void) {
    char dest[4];
    char src[3];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    char *sub = dest;
    char *model = NULL;
    size_t hl, nl, i, j;
    errno_t rc;

    NONDET_ARRAY(dest, "abc");
    NONDET_ARRAY(src, "bc");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));

    rc = strstr_s(dest, dmax, src, slen, &sub);

    for (hl = 0; hl < dmax && dest[hl]; hl++)
        ;
    for (nl = 0; nl < slen && src[nl]; nl++)
        ;
    if (slen > dmax && (nl > dmax || nl > hl))
        model = NULL;
    else if (!nl)
        model = dest;
    else
        for (i = 0; !model && i + nl <= hl; i++) {
            for (j = 0; j < nl && dest[i + j] == src[j]; j++)
                ;
            if (j == nl)
                model = dest + i;
        }
    if (dmax == 0 || (slen == 0 && src[0])) {
        assert(rc == ESZEROL);
        assert(sub == NULL);
    } else {
        assert(rc == (model ? EOK : ESNOTFND));
        assert(sub == model);
    }
    return 0;
}
