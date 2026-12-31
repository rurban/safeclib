/* wcsrtou8_s: any 2 wide chars, dmax <= sizeof dest, any len; one call
   converts at most len bytes, stops before a sequence without room, and
   advances *srcp past the converted wide chars, EILSEQ for surrogates and
   beyond U+10FFFF, the clearing, nothing past dmax written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "verify_u8b.h"
#include "extu8/wcsrtou8_s.c"

int main(void) {
    char8_t dest[5];
    char8_t orig[5];
    char8_t model[8];
    wchar_t src[3];
    const wchar_t *p = src;
    mbstate_t ps;
    rsize_t dmax = NONDET_UINT(5);
    rsize_t len = NONDET_UINT(5);
    size_t retval = 99, written = 0, i;
    errno_t rc, expect = EOK;
    int j;

    NONDET_ARRAY(dest, "abcd");
    NONDET_ARRAY(src, {0xe4, 0x20ac, 0});
    ASSUME(dmax >= 1 && dmax <= sizeof(dest));
    src[2] = L'\0';
    memcpy(orig, dest, sizeof(dest));
    memset(&ps, 0, sizeof(ps));

    rc = wcsrtou8_s(&retval, dest, dmax, &p, len, &ps);

    for (i = 0; written < len && src[i]; i++) {
        const int b = u8b_cplen((uint32_t)src[i]);
        if (!b) {
            expect = EILSEQ;
            break;
        }
        if (written + (size_t)b > len || (rsize_t)b >= dmax - written)
            break;
        for (j = 0; j < b; j++)
            model[written + j] = u8b_byte((uint32_t)src[i], j);
        written += (size_t)b;
    }
    assert(p == src + i);
    if (expect) {
        assert(rc == EILSEQ);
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
