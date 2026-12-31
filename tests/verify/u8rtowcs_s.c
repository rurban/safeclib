/* u8rtowcs_s: any 3 byte UTF-8 src, dmax <= sizeof dest, any len, dest or
   NULL; one call decodes at most len and dmax - 1 code points, advances
   *srcp past them, EILSEQ at an illegal sequence with *srcp on it, the
   clearing, nothing past dmax written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "verify_u8b.h"
#include "extu8/u8rtowcs_s.c"

int main(void) {
    wchar_t dest[3];
    wchar_t orig[3];
    char8_t src[4];
    const char8_t *p = src;
    mbstate_t ps;
    rsize_t dmax = NONDET_UINT(3);
    rsize_t len = NONDET_UINT(3);
    const bool nodest = NONDET_BOOL(false);
    size_t retval = 99, n = 0, i = 0;
    int invalid = 0;
    errno_t rc;

    NONDET_ARRAY(dest, {L'x', L'y', L'z'});
    NONDET_ARRAY(src, {0xc3, 0xa4, 'a', 0});
    ASSUME(dmax >= 1 && dmax <= 3);
    src[3] = '\0';
    memcpy(orig, dest, sizeof(dest));
    memset(&ps, 0, sizeof(ps));

    rc = u8rtowcs_s(&retval, nodest ? NULL : dest, dmax, &p, len, &ps);

    /* the model: n code points up to the stop at len, the NUL, an illegal
       sequence, or the room for the final L'\0' */
    while (n < len && src[i]) {
        uint32_t cp;
        const int l = u8b_dec(src + i, sizeof(src) - i, &cp);
        if (!l) {
            invalid = 1;
            break;
        }
        if (!nodest && n + 1 >= dmax)
            break;
        if (!nodest)
            assert(dest[n] == (wchar_t)cp || rc != EOK);
        i += (size_t)l;
        n++;
    }
    assert(p == src + i);
    if (invalid) {
        assert(rc == EILSEQ && retval == 0);
#ifdef SAFECLIB_STR_NULL_SLACK
        if (!nodest)
            for (i = 0; i < dmax; i++)
                assert(dest[i] == L'\0');
#endif
    } else {
        assert(rc == EOK && retval == n);
#ifdef SAFECLIB_STR_NULL_SLACK
        if (!nodest)
            for (i = n; i < dmax; i++)
                assert(dest[i] == L'\0');
#endif
    }
    for (i = nodest ? 0 : dmax; i < 3; i++)
        assert(dest[i] == orig[i]);
    return 0;
}
