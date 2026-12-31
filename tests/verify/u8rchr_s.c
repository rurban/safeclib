/* u8rchr_s: dest maybe unterminated, dmax <= sizeof dest, any ch; the last
   ch within the string including its NUL, ESZEROL for an empty string.
   SPDX-License-Identifier: MIT */
#include "verify.h"
/* esbmc has no model of the libc memrchr(): use the portable loop */
#undef HAVE_MEMRCHR
#include "extu8/u8nlen_s.c"
#include "extmem/memrchr_s.c"
#include "extu8/u8rchr_s.c"

int main(void) {
    char8_t dest[4];
    rsize_t dmax = NONDET_UINT(4);
    int ch = NONDET_INT(0xa4);
    char8_t *res = dest;
    char8_t *expect = NULL;
    size_t i, len, end;
    errno_t rc;

    NONDET_ARRAY(dest, {'a', 0xa4, 'a', 0xa4});
    ASSUME(dmax <= sizeof(dest));
    ASSUME(ch >= -1);

    rc = u8rchr_s(dest, dmax, ch, &res);

    for (len = 0; len < dmax && dest[len]; len++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL && res == NULL);
    } else if (ch > 255) {
        assert(rc == ESLEMAX && res == NULL);
    } else if (len == 0) {
        assert(rc == ESZEROL && res == NULL);
    } else {
        end = len < dmax ? len + 1 : dmax;
        for (i = 0; i < end; i++)
            if (dest[i] == (char8_t)ch)
                expect = dest + i;
        assert(rc == (expect ? EOK : ESNOTFND));
        assert(res == expect);
    }
    return 0;
}
