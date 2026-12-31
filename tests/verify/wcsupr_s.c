/* wcsupr_s: unterminated src, slen <= sizeof src, any wide chars; only the
   chars before the first NUL within slen are uppercased, ASCII as
   toupper().
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extwchar/towctrans.c"
#include "extwchar/wcsupr_s.c"
#include <ctype.h>

int main(void) {
    wchar_t src[3];
    wchar_t orig[3];
    rsize_t slen = NONDET_UINT(2);
    size_t len, i;
    errno_t rc;

    NONDET_ARRAY(src, L"a\xdf");
    ASSUME(slen <= 3);
    memcpy(orig, src, sizeof(src));

    rc = wcsupr_s(src, slen);

    assert(rc == EOK);
    for (len = 0; len < slen && orig[len]; len++)
        ;
    for (i = 0; i < len; i++) {
        if ((uint32_t)orig[i] < 128)
            assert(src[i] == toupper(orig[i]));
        else if ((uint32_t)orig[i] > 0x1e943)
            assert(src[i] == orig[i]);
    }
    for (i = len; i < 3; i++)
        assert(src[i] == orig[i]);
    return 0;
}
