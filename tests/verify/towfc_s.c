/* towfc_s: any code point, dmax <= sizeof dest; the argument errors write
   nothing, the folding is 1-3 chars and terminated or -ESNOTFND with the
   char itself, ASCII as tolower(), nothing written past dest[3]. Needs
   VERIFY_UNWIND=130 for the table searches.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/towctrans.c"
#include "extwchar/towfc_s.c"
#include <ctype.h>

int main(void) {
    wchar_t dest[5];
    wchar_t orig[5];
    rsize_t dmax = NONDET_UINT(4);
    uint32_t src = NONDET_UINT(0x1e9e);
    int rc, i;

    NONDET_ARRAY(dest, L"abcd");
    ASSUME(dmax <= 5);
    memcpy(orig, dest, sizeof(dest));

    rc = towfc_s(dest, dmax, src);

    if (dmax < 4) {
        assert(rc == -ESLEMIN);
        assert(!memcmp(dest, orig, sizeof(dest)));
    } else {
        assert(rc == -ESNOTFND || (rc >= 1 && rc <= 3));
        if (rc < 0) {
            assert((uint32_t)dest[0] == src);
            assert(dest[1] == L'\0');
        } else {
            for (i = 0; i < rc; i++)
                assert(dest[i] != L'\0');
            assert(dest[rc] == L'\0');
        }
        if (src < 128)
            assert(dest[0] == tolower((int)src));
        if (src > 0x10ffff || (src >= 0xd800 && src < 0xe000))
            assert(rc == -ESNOTFND);
        assert(dest[4] == orig[4]);
    }
    return 0;
}
