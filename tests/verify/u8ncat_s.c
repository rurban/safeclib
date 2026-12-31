/* u8ncat_s: any dest and src bytes (valid and invalid UTF-8, src
   unterminated within slen), dmax <= sizeof dest, slen <= sizeof src;
   ESUNTERM, src is not read past slen, a character cut by slen is not
   copied, EILSEQ on illegal sequences, the clearing on errors, and
   nothing written past dmax. */
#include "verify.h"
#include "verify_u8a.h"
#include "extu8/u8ncat_s.c"

int main(void) {
    char8_t dest[5];
    char8_t src[3];
    char8_t orig[5];
    rsize_t dmax = NONDET_UINT(5);
    rsize_t slen = NONDET_UINT(3);
    size_t dlen, p, i;
    errno_t rc, expect;

    NONDET_ARRAY(dest, "x");
    NONDET_ARRAY(src, "a\xc3\xa4");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));
    memcpy(orig, dest, sizeof(dest));

    rc = u8ncat_s(dest, dmax, src, slen);

    for (dlen = 0; dlen < dmax && orig[dlen]; dlen++)
        ;
    for (p = 0;;) {
        int len;
        if (dlen == dmax) {
            expect = ESUNTERM;
            break;
        }
        if (dlen + p >= dmax) {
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
            for (i = 0; i < dlen; i++)
                assert(dest[i] == orig[i]);
            for (i = 0; i < p; i++)
                assert(dest[dlen + i] == src[i]);
            p += dlen;
        } else
            p = 0;
        for (i = p; i < dmax; i++)
            assert(dest[i] == '\0');
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
