/* strtolowercase_s: any dest, dmax <= sizeof dest; only ASCII A-Z converted
   up to the terminator or dmax, nothing else written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strtolowercase_s.c"

int main(void) {
    char dest[4];
    char orig[4];
    rsize_t dmax = NONDET_UINT(4);
    size_t len, i;
    errno_t rc;

    NONDET_ARRAY(dest, "aZ_");
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = strtolowercase_s(dest, dmax);

    for (len = 0; len < dmax && orig[len]; len++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
        len = 0;
    } else {
        assert(rc == EOK);
    }
    for (i = 0; i < len; i++)
        assert(dest[i] == (orig[i] >= 'A' && orig[i] <= 'Z'
                               ? (char)(orig[i] + 32)
                               : orig[i]));
    for (i = len; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
