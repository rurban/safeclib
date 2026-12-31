/* strispassword_s: any dest, dmax <= sizeof dest; true iff the terminated
   string is made of the documented minimum of lower and upper case chars,
   digits and specials.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strispassword_s.c"

int main(void) {
    char dest[SAFE_STR_PASSWORD_MIN_LENGTH + 1];
    rsize_t dmax = NONDET_UINT(sizeof(dest));
    size_t i, lower = 0, upper = 0, digits = 0, specials = 0;
    bool ok, model = true;

    NONDET_ARRAY(dest, "aB1!bC");
    ASSUME(dmax <= sizeof(dest));

    ok = strispassword_s(dest, dmax);

    for (i = 0; i < dmax && dest[i]; i++) {
        char c = dest[i];
        if (c >= '0' && c <= '9')
            digits++;
        else if (c >= 'a' && c <= 'z')
            lower++;
        else if (c >= 'A' && c <= 'Z')
            upper++;
        else if (c > ' ' && c < 127)
            specials++;
        else
            model = false;
    }
    if (dmax < SAFE_STR_PASSWORD_MIN_LENGTH || i == 0 || i == dmax)
        model = false;
    if (digits < SAFE_STR_MIN_NUMBERS || lower < SAFE_STR_MIN_LOWERCASE ||
        upper < SAFE_STR_MIN_UPPERCASE || specials < SAFE_STR_MIN_SPECIALS)
        model = false;
    assert(ok == model);
    return 0;
}
