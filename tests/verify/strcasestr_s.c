/* strcasestr_s: unterminated dest, unterminated src of slen <= sizeof src
   <= dmax; the first case-insensitive match of src within dest[0, dmax).
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strcasestr_s.c"

static int upper(char c) {
    unsigned char u = (unsigned char)c;
    return u >= 'a' && u <= 'z' ? u - 'a' + 'A' : u;
}

int main(void) {
    char dest[4];
    char src[2];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t slen = NONDET_UINT(2);
    char *sub = dest;
    char *expect = NULL;
    size_t m, p, k;
    errno_t rc;

    NONDET_ARRAY(dest, "xaB");
    NONDET_ARRAY(src, "Ab");
    ASSUME(dmax <= sizeof(dest));
    ASSUME(slen <= sizeof(src));

    rc = strcasestr_s(dest, dmax, src, slen, &sub);

    if (dmax == 0 || slen == 0) {
        assert(rc == ESZEROL && sub == NULL);
        return 0;
    }
    if (slen > dmax) {
        assert(rc == ESNOTFND && sub == NULL);
        return 0;
    }
    for (m = 0; m < slen && src[m]; m++)
        ;
    if (!m) {
        expect = dest;
    } else {
        for (p = 0; p < dmax && dest[p] && !expect; p++) {
            for (k = 0; k < m && p + k < dmax && dest[p + k]; k++)
                if (upper(dest[p + k]) != upper(src[k]))
                    break;
            if (k == m)
                expect = dest + p;
        }
    }
    assert(rc == (expect ? EOK : ESNOTFND));
    assert(sub == expect);
    return 0;
}
