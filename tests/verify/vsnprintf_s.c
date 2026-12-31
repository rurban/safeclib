/* vsnprintf_s: "%.*s|" of a nondet, maybe unterminated string bounded by a
   nondet precision, with nondet dmax <= sizeof dest: the result, the
   truncation, ESNOSPC with the cleared dest, nothing read past the
   precision and nothing written past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "str/vsnprintf_s.c"

static int call(char *dest, rsize_t dmax, const char *fmt, ...) {
    va_list ap;
    int rc;
    va_start(ap, fmt);
    rc = vsnprintf_s(dest, dmax, fmt, ap);
    va_end(ap);
    return rc;
}

int main(void) {
    char dest[5];
    char orig[5];
    char src[3];
    rsize_t dmax = NONDET_UINT(4);
    int prec = NONDET_INT(2);
    size_t len, l, i;
    int rc;

    NONDET_ARRAY(dest, "wxyz");
    NONDET_ARRAY(src, {'a', 'b', 'c'});
    ASSUME(dmax <= sizeof(dest));
    /* src may be unterminated: the precision bounds it (C11) */
    ASSUME(prec >= 0 && prec <= (int)sizeof(src));
    memcpy(orig, dest, sizeof(dest));

    rc = call(dest, dmax, "%.*s|", prec, src);

    for (l = 0; l < (size_t)prec && src[l]; l++)
        ;
    len = l + 1;
    if (dmax == 0) {
        assert(rc == -ESZEROL);
    } else if (len <= dmax) {
        assert(rc == (int)len);
        for (i = 0; i < l && i < dmax - 1; i++)
            assert(dest[i] == src[i]);
        if (len < dmax) {
            assert(dest[l] == '|');
#ifdef SAFECLIB_STR_NULL_SLACK
            for (i = len; i < dmax; i++)
                assert(dest[i] == '\0');
#endif
        } else {
            /* truncated */
            assert(dest[dmax - 1] == '\0');
        }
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
