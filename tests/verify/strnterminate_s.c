/* strnterminate_s: any dest, dmax <= sizeof dest; the string cut to
   dmax - 1 chars and terminated, its length returned, nothing else written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strnterminate_s.c"

int main(void) {
    char dest[4];
    char orig[4];
    rsize_t dmax = NONDET_UINT(3);
    size_t len, i;
    rsize_t rc;

    NONDET_ARRAY(dest, "xyzw");
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = strnterminate_s(dest, dmax);

    if (dmax == 0) {
        assert(rc == 0);
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    } else {
        for (len = 0; len < dmax - 1 && orig[len]; len++)
            ;
        assert(rc == len);
        assert(dest[len] == '\0');
        for (i = 0; i < sizeof(dest); i++)
            if (i != len)
                assert(dest[i] == orig[i]);
    }
    return 0;
}
