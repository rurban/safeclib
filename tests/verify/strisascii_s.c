/* strisascii_s: unterminated dest of dmax <= sizeof dest; true for a string of
   7-bit chars within dmax, empty too. SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strisascii_s.c"

static bool in_class(char c) { return (unsigned char)c < 128; }

int main(void) {
    char dest[4];
    rsize_t dmax = NONDET_UINT(4);
    size_t i;
    bool ok;

    NONDET_ARRAY(dest, "a\x7f\x80");
    ASSUME(dmax <= sizeof(dest));

    ok = strisascii_s(dest, dmax);

    if (dmax == 0) {
        assert(!ok);
        return 0;
    }
    for (i = 0; i < dmax && dest[i]; i++)
        if (!in_class(dest[i]))
            break;
    assert(ok == ((i == dmax || !dest[i])));
    return 0;
}
