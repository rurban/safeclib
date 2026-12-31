/* strisuppercase_s: any dest, dmax <= sizeof dest; true iff the string up
   to the terminator or dmax is non-empty and only A-Z.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strisuppercase_s.c"

int main(void) {
    char dest[4];
    rsize_t dmax = NONDET_UINT(4);
    size_t i;
    bool ok, model;

    NONDET_ARRAY(dest, "ABC");
    ASSUME(dmax <= sizeof(dest));

    ok = strisuppercase_s(dest, dmax);

    model = dmax > 0 && dest[0] != '\0';
    for (i = 0; i < dmax && dest[i]; i++)
        if (dest[i] < 'A' || dest[i] > 'Z')
            model = false;
    assert(ok == model);
    return 0;
}
