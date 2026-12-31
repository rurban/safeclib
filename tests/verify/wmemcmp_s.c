/* wmemcmp_s: any dest and src, dlen/slen <= their sizes; the diff is the
   sign of the first difference within slen <= dlen, else the errors.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/wmemcmp_s.c"

int main(void) {
    wchar_t dest[4];
    wchar_t src[4];
    rsize_t dlen = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(3);
    int diff = 5;
    int model = 0;
    size_t i;
    errno_t rc;

    NONDET_ARRAY(dest, L"abc");
    NONDET_ARRAY(src, L"abd");
    ASSUME(dlen <= 4);
    ASSUME(slen <= 4);

    rc = wmemcmp_s(dest, dlen, src, slen, &diff);

    if (dlen == 0 || slen == 0) {
        assert(rc == ESZEROL && diff == -1);
    } else if (slen > dlen) {
        assert(rc == ESNOSPC && diff == -1);
    } else {
        for (i = 0; i < slen; i++) {
            if (dest[i] != src[i]) {
                model = dest[i] < src[i] ? -1 : 1;
                break;
            }
        }
        assert(rc == EOK);
        assert(diff == model);
    }
    return 0;
}
