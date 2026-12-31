/* strljustify_s: any dest after a whitespace byte, dmax <= sizeof dest; the
   text shifted left over its leading whitespace, ESUNTERM and cleared if
   unterminated, nothing written before dest or past dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strljustify_s.c"

int main(void) {
    char buf[5];
    char orig[5];
    char *dest = buf + 1;
    const char *od = orig + 1;
    rsize_t dmax = NONDET_UINT(4);
    size_t len, lead, i;
    errno_t rc;

    NONDET_ARRAY(buf, " \t a");
    ASSUME(buf[0] == ' ' || buf[0] == '\t');
    ASSUME(dmax <= sizeof(buf) - 1);
    memcpy(orig, buf, sizeof(buf));

    rc = strljustify_s(dest, dmax);

    assert(buf[0] == orig[0]);
    for (len = 0; len < dmax && od[len]; len++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (dmax == 1) {
        assert(rc == EOK);
        assert(dest[0] == '\0');
    } else if (len == dmax) {
        assert(rc == ESUNTERM);
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
    } else {
        assert(rc == EOK);
        for (lead = 0; od[lead] == ' ' || od[lead] == '\t'; lead++)
            ;
        if (lead) {
            for (i = 0; i < len - lead; i++)
                assert(dest[i] == od[lead + i]);
            assert(dest[len - lead] == '\0');
            for (i = len - lead + 1; i < len; i++)
                assert(dest[i] == (i >= lead ? ' ' : od[i]));
        } else {
            for (i = 0; i < len; i++)
                assert(dest[i] == od[i]);
        }
        for (i = len; i < dmax; i++)
            assert(dest[i] == od[i]);
    }
    for (i = dmax; i < sizeof(buf) - 1; i++)
        assert(dest[i] == od[i]);
    return 0;
}
