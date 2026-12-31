/* wcsstr_s: unterminated dest and src, dmax/slen <= their sizes; the first
   match of the slen-bounded src in the dmax-bounded dest, or the errors.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/wcsstr_s.c"

int main(void) {
    wchar_t dest[4];
    wchar_t src[3];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    wchar_t *sub = dest + 1;
    wchar_t *model = NULL;
    size_t m, p;
    errno_t rc;

    NONDET_ARRAY(dest, L"abc");
    NONDET_ARRAY(src, L"bc");
    ASSUME(dmax <= 4);
    ASSUME(slen <= 3);

    rc = wcsstr_s(dest, dmax, src, slen, &sub);

    if (dmax == 0) {
        assert(rc == ESZEROL && sub == NULL);
    } else if (!src[0]) {
        /* src[0] is read even with slen 0, see the @pre */
        assert(rc == EOK && sub == dest);
    } else if (slen == 0) {
        assert(rc == ESZEROL && sub == NULL);
    } else {
        for (m = 0; m < slen && src[m]; m++)
            ;
        for (p = 0; !model && p < dmax && dest[p]; p++) {
            if (p + m <= dmax && !memcmp(dest + p, src, m * sizeof(wchar_t)))
                model = dest + p;
        }
        assert(sub == model);
        assert(rc == (model ? EOK : ESNOTFND));
    }
    return 0;
}
