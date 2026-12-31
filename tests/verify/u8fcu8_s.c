/* u8fcu8_s: any ASCII, stray continuation and 0xf5-0xff bytes in dest and
   src (invalid UTF-8, unterminated within dmax/slen too), dmax <= sizeof
   dest, slen <= sizeof src; neither is read past dmax/slen, a found
   substring lies within dmax, and the case-insensitive ASCII byte search.
   Valid multi-byte sequences would search the full fold tables, too large
   for the checker; the fuzzer covers them. Needs VERIFY_UNWIND=3. Also run
   for u8ifcu8_s. */
#include "verify.h"
#include "extwchar/towctrans.c"
#include "extu8/u8fc_tbl.c"
#include "extu8/u8fcu8_s.c"
#ifdef FCU8_CALL
#include "extu8/u8ifcu8_s.c"
#else
#define FCU8_CALL(dest, dmax, src, slen, subp)                                 \
    u8fcu8_s(dest, dmax, src, slen, subp)
#endif

static int v_lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

int main(void) {
    char8_t dest[2];
    char8_t src[1];
    rsize_t dmax = NONDET_UINT(2);
    rsize_t slen = NONDET_UINT(1);
    char8_t *sub;
    size_t dlen, len, p, i;
    int ascii = 1;
    errno_t rc;

    NONDET_ARRAY(dest, {'b', 'A'});
    NONDET_ARRAY(src, {'a'});
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));
    for (i = 0; i < sizeof(dest); i++)
        ASSUME(dest[i] < 0xc0 || dest[i] >= 0xf5);
    for (i = 0; i < sizeof(src); i++)
        ASSUME(src[i] < 0xc0 || src[i] >= 0xf5);

    rc = FCU8_CALL(dest, dmax, src, slen, &sub);

    if (dmax == 0 || slen == 0) {
        assert(rc == ESZEROL);
        assert(sub == NULL);
        return 0;
    }
    assert(rc == EOK || rc == ESNOTFND || rc == EILSEQ);
    assert(rc == EOK ? sub >= dest && sub < dest + dmax : sub == NULL);
    for (dlen = 0; dlen < dmax && dest[dlen]; dlen++)
        if (dest[dlen] >= 0x80)
            ascii = 0;
    for (len = 0; len < slen && src[len]; len++)
        if (src[len] >= 0x80)
            ascii = 0;
    if (!ascii)
        return 0;
    for (p = 0; p < dlen; p++) {
        for (i = 0; i < len && p + i < dlen; i++)
            if (v_lower(dest[p + i]) != v_lower(src[i]))
                break;
        if (i == len)
            break;
    }
    if (p < dlen) {
        assert(rc == EOK);
        assert(sub == dest + p);
    } else {
        assert(rc == ESNOTFND);
    }
    return 0;
}
