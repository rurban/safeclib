/* strrchr_s: any dest, dmax <= sizeof dest, any ch; the last (char)ch in the
   string including its terminator, or in the dmax chars if unterminated.
   SPDX-License-Identifier: MIT */
#include "verify.h"
/* esbmc has no model of the libc memrchr: check the portable loop */
#undef HAVE_MEMRCHR
#include "extmem/memrchr_s.c"
#include "extstr/strrchr_s.c"

int main(void) {
    char dest[4];
    rsize_t dmax = NONDET_UINT(4);
    int ch = NONDET_INT('b');
    char *result = dest;
    char *model = NULL;
    size_t len, n, i;
    errno_t rc;

    NONDET_ARRAY(dest, "abb");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(ch >= -128 && ch <= 256);

    rc = strrchr_s(dest, dmax, ch, &result);

    for (len = 0; len < dmax && dest[len]; len++)
        ;
    n = len < dmax ? len + 1 : dmax;
    for (i = 0; i < n; i++)
        if (dest[i] == (char)ch)
            model = dest + i;
    if (dmax == 0 || (ch <= 255 && len == 0)) {
        assert(rc == ESZEROL);
        assert(result == NULL);
    } else if (ch > 255) {
        assert(rc == ESLEMAX);
        assert(result == NULL);
    } else {
        assert(rc == (model ? EOK : ESNOTFND));
        assert(result == model);
    }
    return 0;
}
