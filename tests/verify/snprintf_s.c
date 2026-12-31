/* snprintf_s: "%d" of a nondet int with nondet dmax <= sizeof dest: the
   result, the truncation when only the NUL does not fit, ESNOSPC with the
   cleared dest when more does not fit, and nothing written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "str/vsnprintf_s.c"
#include "str/snprintf_s.c"

int main(void) {
    char dest[5];
    char orig[5];
    char digits[6];
    char expect[6];
    rsize_t dmax = NONDET_UINT(4);
    int v = NONDET_INT(-12);
    unsigned int u;
    size_t len = 0, n = 0, i;
    int rc;

    NONDET_ARRAY(dest, "wxyz");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(v > -10000 && v < 100000);
    memcpy(orig, dest, sizeof(dest));

    rc = snprintf_s(dest, dmax, "%d", v);

    /* the expected decimal string */
    u = v < 0 ? 0U - (unsigned int)v : (unsigned int)v;
    do {
        digits[n++] = (char)('0' + u % 10);
        u /= 10;
    } while (u);
    if (v < 0)
        expect[len++] = '-';
    while (n)
        expect[len++] = digits[--n];

    if (dmax == 0) {
        assert(rc == -ESZEROL);
    } else if (len < dmax) {
        assert(rc == (int)len);
        for (i = 0; i < len; i++)
            assert(dest[i] == expect[i]);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (; i < dmax; i++)
            assert(dest[i] == '\0');
#else
        assert(dest[len] == '\0');
#endif
    } else if (len == dmax) {
        /* truncated */
        assert(rc == (int)len);
        for (i = 0; i < dmax - 1; i++)
            assert(dest[i] == expect[i]);
        assert(dest[dmax - 1] == '\0');
    } else {
        assert(rc == -ESNOSPC);
#ifdef SAFECLIB_STR_NULL_SLACK
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
#else
        assert(dest[0] == '\0');
#endif
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
