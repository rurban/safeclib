/* strfirstchar_s: unterminated dest of dmax <= sizeof dest, any c; the
   first c before the NUL within dest[0, dmax).
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strfirstchar_s.c"

int main(void) {
    char dest[4];
    rsize_t dmax = NONDET_UINT(4);
    char c = NONDET_CHAR('c');
    char *first = dest + 1;
    char *expect = NULL;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, "abcd");
    ASSUME(dmax <= sizeof(dest));

    rc = strfirstchar_s(dest, dmax, c, &first);

    if (dmax == 0) {
        assert(rc == ESZEROL && first == NULL);
        return 0;
    }
    for (i = 0; i < dmax && dest[i]; i++) {
        if (dest[i] == c) {
            expect = dest + i;
            break;
        }
    }
    assert(rc == (expect ? EOK : ESNOTFND));
    assert(first == expect);
    return 0;
}
