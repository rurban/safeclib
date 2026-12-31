/* u8fc_s: any src bytes (valid and invalid UTF-8), dmax <= sizeof dest;
   EILSEQ on illegal sequences, ASCII lowercased, the needed length in
   *lenp, ESNOSPC when it does not fit, the slack cleared, and nothing
   written past dmax. The fold tables are only searched up to the unwind
   bound. */
#include "verify.h"
#include "verify_u8a.h"
#include "extwchar/towctrans.c"
#include "extu8/u8fc_tbl.c"
#include "extu8/u8fc_s.c"

int main(void) {
    char8_t dest[4];
    char8_t orig[4];
    char8_t src[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t len;
    size_t i, slen;
    int valid = 1, ascii = 1;
    errno_t rc;

    NONDET_ARRAY(dest, "xyz");
    NONDET_ARRAY(src, "A\xc3\x84");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(src[3] == '\0'); /* src is a string */
    memcpy(orig, dest, sizeof(dest));

    rc = u8fc_s(dest, dmax, src, &len);

    for (slen = 0; src[slen]; slen++)
        if (src[slen] >= 0x80)
            ascii = 0;
    for (i = 0; i < slen;) {
        int n = v_seqlen(src + i, slen - i);
        if (!n) {
            valid = 0;
            break;
        }
        i += (size_t)n;
    }
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (!valid) {
        assert(rc == EILSEQ);
        assert(dest[0] == '\0');
    } else if (len < dmax) {
        assert(rc == EOK);
        if (ascii) {
            assert(len == slen);
            for (i = 0; i < slen; i++)
                assert(dest[i] ==
                       (src[i] >= 'A' && src[i] <= 'Z' ? src[i] + 32 : src[i]));
        }
        for (i = len; i < dmax; i++)
            assert(dest[i] == '\0');
    } else {
        assert(rc == ESNOSPC);
        assert(dest[0] == '\0');
        if (ascii)
            assert(len == slen);
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
