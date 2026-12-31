/* strlastchar_s: any dest, dmax <= sizeof dest, any c; the last c in the
   string up to the terminator or dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strlastchar_s.c"

int main(void) {
    char dest[4];
    rsize_t dmax = NONDET_UINT(4);
    char c = NONDET_CHAR('b');
    char *last = dest;
    char *model = NULL;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, "abb");
    ASSUME(dmax <= sizeof(dest));

    rc = strlastchar_s(dest, dmax, c, &last);

    for (i = 0; i < dmax && dest[i]; i++)
        if (dest[i] == c)
            model = dest + i;
    if (dmax == 0)
        assert(rc == ESZEROL);
    else
        assert(rc == (model ? EOK : ESNOTFND));
    assert(last == model);
    return 0;
}
