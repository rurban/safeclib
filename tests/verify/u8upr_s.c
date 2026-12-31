/* u8upr_s: dest maybe unterminated, dmax <= sizeof dest; the uppercased
   UTF-8 string if it fits with its NUL, the slack cleared, EILSEQ for an
   illegal or truncated sequence, ESNOSPC if the result grows past dmax,
   dest unchanged on errors, nothing past dmax written. The locale dependent
   libc towupper() has no esbmc model: it is replaced by a fixed mapping
   with ASCII, same length (U+00E4), growing (U+023F -> U+2C7E) and
   shrinking (U+0131 -> I) cases.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "verify_u8b.h"
#include <wctype.h>

static wint_t verify_towupper(wint_t c) {
    if (c >= 'a' && c <= 'z')
        return c - 32;
    if (c == 0xe4)
        return 0xc4;
    if (c == 0x23f)
        return 0x2c7e;
    if (c == 0x131)
        return 'I';
    return c;
}
#define towupper verify_towupper
#include "extu8/u8upr_s.c"

int main(void) {
    char8_t dest[4];
    char8_t orig[4];
    char8_t model[16];
    rsize_t dmax = NONDET_UINT(4);
    size_t i = 0, used = 0;
    errno_t rc, expect = EOK;
    int j;

    NONDET_ARRAY(dest, {0xc8, 0xbf, 'a', 0});
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = u8upr_s(dest, dmax);

    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else {
        while (i < dmax && orig[i]) {
            uint32_t cp;
            const int l = u8b_dec(orig + i, dmax - i, &cp);
            if (!l) {
                expect = EILSEQ;
                break;
            }
            cp = (uint32_t)verify_towupper((wint_t)cp);
            for (j = 0; j < u8b_cplen(cp); j++)
                model[used++] = u8b_byte(cp, j);
            i += (size_t)l;
        }
        if (expect == EOK && used + 1 > dmax)
            expect = ESNOSPC;
        assert(rc == expect);
    }
    if (rc == EOK) {
        for (i = 0; i < used; i++)
            assert(dest[i] == model[i]);
        for (; i < dmax; i++)
            assert(dest[i] == '\0');
        for (; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    } else {
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    }
    return 0;
}
