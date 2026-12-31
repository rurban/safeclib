/* u8towcs_s: any 3 byte UTF-8 src, dmax <= sizeof dest, any len, dest or
   NULL; the decoding as by RFC 3629, EILSEQ for illegal sequences, ESNOSPC
   for len or dest too small, the clearing, nothing past dmax written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "verify_u8b.h"
#include "extu8/u8towcs_s.c"

int main(void) {
    wchar_t dest[3];
    wchar_t orig[3];
    wchar_t model[3];
    char8_t src[4];
    rsize_t dmax = NONDET_UINT(3);
    rsize_t len = NONDET_UINT(3);
    const bool nodest = NONDET_BOOL(false);
    size_t retval = 99, k = 0, i = 0;
    int invalid = 0;
    errno_t rc, expect = EOK;

    NONDET_ARRAY(dest, {L'x', L'y', L'z'});
    NONDET_ARRAY(src, {0xc3, 0xa4, 'a', 0});
    ASSUME(dmax <= 3);
    src[3] = '\0';
    memcpy(orig, dest, sizeof(dest));

    rc = u8towcs_s(&retval, nodest ? NULL : dest, dmax, src, len);

    while (src[i]) {
        uint32_t cp;
        const int l = u8b_dec(src + i, sizeof(src) - i, &cp);
        if (!l) {
            invalid = 1;
            break;
        }
        model[k++] = (wchar_t)cp;
        i += (size_t)l;
    }
    if (nodest) {
        assert(rc == (invalid ? EILSEQ : EOK));
        assert(retval == (invalid ? 0 : k));
        for (i = 0; i < 3; i++)
            assert(dest[i] == orig[i]);
        return 0;
    }
    if (dmax == 0) {
        assert(rc == ESZEROL && retval == 0);
        for (i = 0; i < 3; i++)
            assert(dest[i] == orig[i]);
        return 0;
    }
    for (i = 0; i <= k; i++) {
        if (i == k) {
            if (invalid)
                expect = EILSEQ;
            break;
        }
        if (i >= len || i + 1 >= dmax) {
            expect = ESNOSPC;
            break;
        }
    }
    assert(rc == expect);
    if (rc == EOK) {
        assert(retval == k);
        for (i = 0; i < k; i++)
            assert(dest[i] == model[i]);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (; i < dmax; i++)
            assert(dest[i] == L'\0');
#endif
    } else {
        assert(retval == 0);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < dmax; i++)
            assert(dest[i] == L'\0');
#endif
    }
    for (i = dmax; i < 3; i++)
        assert(dest[i] == orig[i]);
    return 0;
}
