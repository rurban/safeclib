/* strlastsame_s: any dest and src, dmax <= sizeof dest; the index of the
   last same char before a terminator in either or dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strlastsame_s.c"

int main(void) {
    char dest[4];
    char src[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t result = 42;
    size_t i, model = 0;
    bool found = false;
    errno_t rc;

    NONDET_ARRAY(dest, "abc");
    NONDET_ARRAY(src, "xbc");
    /* src may be unterminated: it is not read past dmax <= sizeof(src) */
    ASSUME(dmax <= sizeof(dest));

    rc = strlastsame_s(dest, dmax, src, &result);

    for (i = 0; i < dmax && dest[i] && src[i]; i++)
        if (dest[i] == src[i]) {
            found = true;
            model = i;
        }
    if (dmax == 0)
        assert(rc == ESZEROL);
    else
        assert(rc == (found ? EOK : ESNOTFND));
    assert(result == model);
    return 0;
}
