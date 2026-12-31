/* towupper: safeclib's replacement _towupper(), wc < 128 ? toupper(wc) :
   _towcase(wc, 0), for any code point; ASCII, surrogates and beyond the
   case mappings stay as is, the result is uppercase. Needs
   VERIFY_UNWIND=130 for the table searches.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/towctrans.c"
#include <ctype.h>

int main(void) {
    uint32_t wc = NONDET_UINT(0xdf);
    uint32_t u = _towupper(wc);

    if (wc >= 'a' && wc <= 'z')
        assert(u == wc - 32);
    else if (wc < 128 || wc > 0x1e943 || (wc >= 0xd800 && wc < 0xe000))
        assert(u == wc);
    /* U+00DF has no simple uppercase */
    if (wc == 0xdf)
        assert(u == wc);
    /* idempotent */
    assert(_towupper(u) == u);
    return 0;
}
