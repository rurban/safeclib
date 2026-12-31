/* strchr_s: unterminated dest of dmax <= sizeof dest, any ch <= 255; the
   first ch before or at the NUL within dest[0, dmax).
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strchr_s.c"

int main(void) {
    char dest[4];
    rsize_t dmax = NONDET_UINT(3);
    int ch = NONDET_INT('c');
    char *res = dest;
    char *expect = NULL;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, "abc");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(ch >= -128);

    rc = strchr_s(dest, dmax, ch, &res);

    if (dmax == 0) {
        assert(rc == ESZEROL && res == NULL);
    } else if (ch > 255) {
        assert(rc == ESLEMAX && res == NULL);
    } else {
        for (i = 0; i < dmax; i++) {
            if (dest[i] == (char)ch) {
                expect = dest + i;
                break;
            }
            if (!dest[i])
                break;
        }
        assert(rc == (expect ? EOK : ESNOTFND));
        assert(res == expect);
    }
    return 0;
}
