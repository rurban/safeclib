/* strishex_s: unterminated dest of dmax <= sizeof dest; true for a non-empty
   string of [0-9a-fA-F] within dmax. SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strishex_s.c"

static bool in_class(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
           (c >= 'A' && c <= 'F');
}

int main(void) {
    char dest[4];
    rsize_t dmax = NONDET_UINT(4);
    size_t i;
    bool ok;

    NONDET_ARRAY(dest, "0aF9");
    ASSUME(dmax <= sizeof(dest));

    ok = strishex_s(dest, dmax);

    if (dmax == 0) {
        assert(!ok);
        return 0;
    }
    for (i = 0; i < dmax && dest[i]; i++)
        if (!in_class(dest[i]))
            break;
    assert(ok == (i && (i == dmax || !dest[i])));
    return 0;
}
