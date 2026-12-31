/* strerror_s: the safeclib errnums (others need the libc strerror),
   dmax <= sizeof dest; the message, the truncation with "...", ESLEMIN
   with the clearing, and nothing written past dmax. */
#include "verify.h"
#include "str/strerror_s.c"

int main(void) {
    static const char *const msgs[] = {"null ptr",
                                       "length is zero",
                                       "length is below min",
                                       "length exceeds RSIZE_MAX",
                                       "overlap undefined",
                                       "empty string",
                                       "not enough space",
                                       "unterminated string",
                                       "no difference",
                                       "not found",
                                       "wrong size"};
    /* no strlen(): its loop would exceed the unwind bound */
    static const size_t lens[] = {8, 14, 19, 24, 17, 12, 16, 19, 13, 9, 10};
    char dest[5];
    char orig[5];
    rsize_t dmax = NONDET_UINT(5);
    errno_t errnum = NONDET_INT(ESNOTFND);
    const char *msg;
    size_t len, i;
    errno_t rc;

    NONDET_ARRAY(dest, "abcde");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(errnum >= ESNULLP && errnum <= ESLAST);
    memcpy(orig, dest, sizeof(dest));

    rc = strerror_s(dest, dmax, errnum);

    msg = msgs[errnum - ESNULLP];
    len = lens[errnum - ESNULLP];
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (len < dmax) {
        assert(rc == EOK);
        for (i = 0; i <= len; i++)
            assert(dest[i] == msg[i]);
    } else if (dmax > 3) {
        assert(rc == ESNOSPC);
        for (i = 0; i < dmax - 4; i++)
            assert(dest[i] == msg[i]);
        assert(dest[dmax - 4] == '.' && dest[dmax - 3] == '.' &&
               dest[dmax - 2] == '.' && dest[dmax - 1] == '\0');
    } else {
        assert(rc == ESLEMIN);
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
