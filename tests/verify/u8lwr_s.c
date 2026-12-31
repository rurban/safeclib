/* u8lwr_s: any dest bytes (valid and invalid UTF-8, unterminated within
   dmax too), dmax <= sizeof dest, "C" locale; EILSEQ on illegal
   sequences, ASCII lowercased, ESNOSPC when the result does not fit,
   dest unchanged on errors, the slack cleared, nothing written past
   dmax. towlower() is modelled for the checker. */
#include "verify.h"
#include "verify_u8a.h"
#include "extu8/u8lwr_s.c"

#ifdef VERIFY_NONDET
/* the model checker has no towlower(): the "C" locale one */
wint_t towlower(wint_t wc) { return wc >= L'A' && wc <= L'Z' ? wc + 32 : wc; }
#endif

int main(void) {
    char8_t dest[4];
    char8_t orig[4];
    rsize_t dmax = NONDET_UINT(4);
    size_t i, len;
    int valid = 1;
    errno_t rc;

    NONDET_ARRAY(dest, "A\xc3\xa4");
    ASSUME(dmax <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = u8lwr_s(dest, dmax);

    if (dmax == 0) {
        assert(rc == ESZEROL);
        return 0;
    }
    for (i = 0; i < dmax && orig[i];) {
        int n = v_seqlen(orig + i, dmax - i);
        if (!n) {
            valid = 0;
            break;
        }
        i += (size_t)n;
    }
    len = i;
    if (!valid) {
        assert(rc == EILSEQ);
    } else if (len == dmax) {
        assert(rc == ESNOSPC);
    } else {
        assert(rc == EOK);
        for (i = 0; i < len; i++)
            assert(dest[i] ==
                   (orig[i] >= 'A' && orig[i] <= 'Z' ? orig[i] + 32 : orig[i]));
        for (; i < dmax; i++)
            assert(dest[i] == '\0');
    }
    if (rc != EOK)
        dmax = 0;
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
