/* wcscmp_s: unterminated dest and src, dmax/smax <= their sizes, any wide
   chars, also beyond Unicode; the result is the clamped difference of the
   first differing chars within both bounds, or 0, and nothing is written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/wcscmp_s.c"

int main(void) {
    wchar_t dest[4];
    wchar_t src[4];
    wchar_t dorig[4];
    wchar_t sorig[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t smax = NONDET_UINT(3);
    int result = -1;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, L"abc");
    NONDET_ARRAY(src, L"abd");
    ASSUME(dmax <= 4);
    ASSUME(smax <= 4);
    memcpy(dorig, dest, sizeof(dest));
    memcpy(sorig, src, sizeof(src));

    rc = wcscmp_s(dest, dmax, src, smax, &result);

    if (dmax == 0 || smax == 0) {
        assert(rc == ESZEROL && result == 0);
    } else {
        for (i = 0;
             i < dmax && i < smax && dest[i] && src[i] && dest[i] == src[i];
             i++)
            ;
        assert(rc == EOK);
        if (i < dmax && i < smax) {
            long long diff = (long long)dest[i] - src[i];
            assert(result == (diff > INT_MAX   ? INT_MAX
                              : diff < INT_MIN ? INT_MIN
                                               : (int)diff));
        } else {
            assert(result == 0);
        }
    }
    assert(!memcmp(dest, dorig, sizeof(dest)));
    assert(!memcmp(src, sorig, sizeof(src)));
    return 0;
}
