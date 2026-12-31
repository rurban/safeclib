/* u8width_s: str maybe unterminated or with illegal or truncated
   sequences, smax <= sizeof str; str is not read past smax, the width is
   0 for an empty string, at most one per code point or illegal byte, at
   least 1 for a valid first code point, and the length minus the CR LF
   pairs for ASCII. Only 2 bytes: the binary search in the 1745 entries
   grapheme break table needs VERIFY_UNWIND=12 to be complete (~200s);
   the default unwind 6 covers only the lookups ending within 6 steps.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "verify_u8b.h"
#include "extu8/u8width_s.c"

int main(void) {
    char8_t str[2];
    rsize_t smax = NONDET_UINT(2);
    rsize_t w;
    size_t i, len, units = 0, crlf = 0;
    int ascii = 1;
    uint32_t cp;

    NONDET_ARRAY(str, {'\r', '\n'});
    ASSUME(smax >= 1 && smax <= sizeof(str));

    w = u8width_s(str, smax);

    for (len = 0; len < smax && str[len]; len++) {
        if (str[len] >= 0x80)
            ascii = 0;
        if (len && str[len - 1] == '\r' && str[len] == '\n')
            crlf++;
    }
    for (i = 0; i < len; i++) {
        const int l = u8b_dec(str + i, len - i, &cp);
        units++;
        if (l)
            i += (size_t)l - 1;
    }
    if (!len)
        assert(w == 0);
    else if (ascii)
        assert(w == len - crlf);
    else
        assert(w <= units);
    if (len && u8b_dec(str, len, &cp))
        assert(w >= 1);
    return 0;
}
