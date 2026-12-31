/* u8error_s: dmax <= sizeof dest, a safeclib errnum; the message, its
   truncation with "...", ESLEMIN, and nothing written past dmax. */
#include "verify.h"
#include "str/strerror_s.c"
#include "extu8/u8error_s.c"

int main(void) {
    char8_t dest[6];
    char8_t orig[6];
    rsize_t dmax = NONDET_UINT(6);
    errno_t errnum = NONDET_INT(ESNULLP);
    size_t len, i;
    errno_t rc;

    NONDET_ARRAY(dest, "xxxxx");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(errnum >= ESNULLP && errnum <= ESLAST);
    memcpy(orig, dest, sizeof(dest));
    len = u8errorlen_s(errnum);

    rc = u8error_s(dest, dmax, errnum);

    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (len < dmax) {
        assert(rc == EOK);
        assert(dest[len] == '\0');
    } else if (dmax > 3) {
        assert(rc == ESNOSPC);
        assert(dest[dmax - 4] == '.' && dest[dmax - 1] == '\0');
    } else {
        assert(rc == ESLEMIN);
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
