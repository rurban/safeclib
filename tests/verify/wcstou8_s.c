/* wcstou8_s: any 2 wide chars, dmax <= sizeof dest, any len; the encoding
   of at most len bytes, EILSEQ for surrogates and beyond U+10FFFF, ESNOSPC
   without room, the clearing, nothing past dmax written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "verify_u8b.h"
#include "extu8/wcstou8_s.c"

int main(void) {
    char8_t dest[5];
    char8_t orig[5];
    char8_t model[8];
    wchar_t src[3];
    rsize_t dmax = NONDET_UINT(5);
    rsize_t len = NONDET_UINT(5);
    rsize_t room;
    size_t retval = 99, written = 0, i;
    errno_t rc, expect = EOK;
    int j;

    NONDET_ARRAY(dest, "abcd");
    NONDET_ARRAY(src, {0xe4, 0x20ac, 0});
    ASSUME(dmax <= sizeof(dest));
    src[2] = L'\0';
    memcpy(orig, dest, sizeof(dest));

    rc = wcstou8_s(&retval, dest, dmax, src, len);

    room = dmax;
    for (i = 0; written < len && src[i]; i++) {
        const int b = u8b_cplen((uint32_t)src[i]);
        if (!b) {
            expect = EILSEQ;
            break;
        }
        if (written + (size_t)b > len)
            break;
        if ((rsize_t)b >= room) {
            expect = ESNOSPC;
            break;
        }
        for (j = 0; j < b; j++)
            model[written + j] = u8b_byte((uint32_t)src[i], j);
        written += (size_t)b;
        room -= (rsize_t)b;
    }
    if (dmax == 0) {
        assert(rc == ESZEROL);
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    } else if (expect) {
        assert(rc == expect);
        assert(retval == 0);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
#endif
    } else {
        assert(rc == EOK);
        assert(retval == written);
        for (i = 0; i < written; i++)
            assert(dest[i] == model[i]);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (; i < dmax; i++)
            assert(dest[i] == '\0');
#endif
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
