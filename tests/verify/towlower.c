/* towlower: safeclib's replacement, wc < 128 ? tolower(wc) :
   _towcase(wc, 1), for any code point; ASCII, surrogates and beyond the
   case mappings stay as is, the result is lowercase. Needs
   VERIFY_UNWIND=130 for the table searches.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/towctrans.c"
#include <ctype.h>

static uint32_t lower(uint32_t wc) {
    return wc < 128 ? (uint32_t)tolower((int)wc) : _towcase(wc, 1);
}

int main(void) {
    uint32_t wc = NONDET_UINT(0x130);
    uint32_t l = lower(wc);

    if (wc >= 'A' && wc <= 'Z')
        assert(l == wc + 32);
    else if (wc < 128 || wc > 0x1e943 || (wc >= 0xd800 && wc < 0xe000))
        assert(l == wc);
    /* idempotent */
    assert(lower(l) == l);
    return 0;
}
