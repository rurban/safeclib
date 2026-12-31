/* wcslwr_s: unterminated src, slen <= sizeof src; only the chars before the
   first NUL within slen are changed. towlower() is unconstrained for esbmc,
   natively its result is checked.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/wcslwr_s.c"

int main(void) {
    wchar_t src[4];
    wchar_t orig[4];
    rsize_t slen = NONDET_UINT(3);
    size_t len, i;
    errno_t rc;

    NONDET_ARRAY(src, L"AbC");
    ASSUME(slen <= 4);
    memcpy(orig, src, sizeof(src));

    rc = wcslwr_s(src, slen);

    assert(rc == EOK);
    for (len = 0; len < slen && orig[len]; len++)
        ;
#ifndef VERIFY_NONDET
    for (i = 0; i < len; i++)
        assert(src[i] == (wchar_t)towlower((wint_t)orig[i]));
#endif
    for (i = len; i < 4; i++)
        assert(src[i] == orig[i]);
    return 0;
}
