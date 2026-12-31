/* wcsnlen_s: any contents, any smax; the length, 0 on errors, and no read
   past the known size of str: the last wide char of it is never read.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "wchar/wcsnlen_s.c"

int main(void) {
    wchar_t str[4];
    rsize_t smax = NONDET_UINT(4);
    size_t len, max;
    rsize_t rc;

    NONDET_ARRAY(str, {L'a', L'b', L'c', L'd'});
    ASSUME(smax <= 6 || smax > RSIZE_MAX_WSTR);

    rc = wcsnlen_s(str, smax);

    /* with the known size of str, smax is limited to its size - 1 */
    max = smax < 4 ? smax : 3;
    for (len = 0; len < max && str[len]; len++)
        ;
    if (smax == 0 || smax > RSIZE_MAX_WSTR)
        assert(rc == 0);
    else
        assert(rc == len);
    assert(wcsnlen_s(NULL, smax) == 0);
    return 0;
}
