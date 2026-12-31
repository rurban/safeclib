/* strnlen_s: any str, smax <= sizeof str or beyond RSIZE_MAX_STR; the
   result and no read past smax. */
#include "verify.h"

int main(void) {
    char str[4];
    rsize_t smax = NONDET_UINT(3);
    size_t n;
    rsize_t len;

    NONDET_ARRAY(str, "abcd");
    ASSUME(smax <= sizeof(str) || smax > RSIZE_MAX_STR);

    len = strnlen_s(str, smax);

    for (n = 0; n < smax && n < sizeof(str) && str[n]; n++)
        ;
    if (smax == 0 || smax > RSIZE_MAX_STR)
        assert(len == 0);
    else
        assert(len == n);
    return 0;
}
