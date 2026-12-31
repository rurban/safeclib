/* u8ncpy_s: any src bytes (valid and invalid UTF-8, unterminated within
   slen), dmax <= sizeof dest, slen <= sizeof src; src is not read past
   slen, a character cut by slen is not copied, EILSEQ on illegal
   sequences, the clearing on errors, and nothing written past dmax. */
#include "verify.h"
#include "verify_u8a.h"
#include "extu8/u8nlen_s.c"
#include "extu8/u8ncpy_s.c"

int main(void) {
    char8_t dest[4];
    char8_t src[4];
    char8_t orig[4];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(3);
    size_t p, i;
    errno_t rc, expect;

    NONDET_ARRAY(dest, "xyz");
    NONDET_ARRAY(src, "a\xc3\xa4");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));
    memcpy(orig, dest, sizeof(dest));

    rc = u8ncpy_s(dest, dmax, src, slen);

    for (p = 0;;) {
        int len;
        if (p >= dmax) {
            expect = ESNOSPC;
            break;
        }
        if (p >= slen || !src[p]) {
            expect = EOK;
            break;
        }
        len = v_seqlen(src + p, slen - p);
        if (!len) {
            int decl = v_decl(src[p]);
            expect = decl && (size_t)decl > slen - p ? EOK : EILSEQ;
            break;
        }
        p += (size_t)len;
    }
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else {
        assert(rc == expect);
        if (rc == EOK) {
            for (i = 0; i < p; i++)
                assert(dest[i] == src[i]);
        } else
            p = 0;
        for (i = p; i < dmax; i++)
            assert(dest[i] == '\0');
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
