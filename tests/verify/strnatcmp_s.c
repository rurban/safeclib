/* strnatcmp_s and strnatcasecmp_s: any dest and src, dmax <= sizeof dest;
   only dmax chars of dest and sizeof src chars of src read, ESUNTERM for an
   unterminated src, else EOK and -1, 0 or 1, 0 for equal strings.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strnatcmp_s.c"

int main(void) {
    char dest[4];
    char src[4];
    rsize_t dmax = NONDET_UINT(4);
    int fold = NONDET_BOOL(0);
    int r = 42;
    size_t i;
    bool same = true;
    errno_t rc;

    NONDET_ARRAY(dest, "a 10");
    NONDET_ARRAY(src, "a9");
    ASSUME(dmax <= sizeof(dest));

    if (fold)
        rc = strnatcasecmp_s(dest, dmax, src, &r);
    else
        rc = strnatcmp_s(dest, dmax, src, &r);

    for (i = 0; i < sizeof(src) && src[i]; i++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
        assert(r == 0);
        return 0;
    }
    if (i < sizeof(src)) {
        /* terminated src: always compared */
        assert(rc == EOK);
        for (i = 0; i < dmax && same; i++) {
            if (dest[i] != src[i])
                same = false;
            else if (!dest[i])
                break;
        }
        if (same)
            assert(r == 0);
    } else {
        assert(rc == EOK || rc == ESUNTERM);
    }
    assert(r == -1 || r == 0 || r == 1);
    if (rc != EOK)
        assert(r == 0);
    return 0;
}
