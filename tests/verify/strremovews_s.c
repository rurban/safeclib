/* strremovews_s: any dest after a whitespace byte, dmax <= sizeof dest; the
   text trimmed and shifted left, the rest of the old text cleared,
   ESUNTERM and cleared if unterminated, nothing written before dest or past
   dmax.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extstr/strremovews_s.c"

int main(void) {
    char buf[5];
    char orig[5];
    char *dest = buf + 1;
    const char *od = orig + 1;
    rsize_t dmax = NONDET_UINT(4);
    size_t len, lead, end, i;
    errno_t rc;

    NONDET_ARRAY(buf, "\t a ");
    ASSUME(buf[0] == ' ' || buf[0] == '\t');
    ASSUME(dmax <= sizeof(buf) - 1);
    memcpy(orig, buf, sizeof(buf));

    rc = strremovews_s(dest, dmax);

    assert(buf[0] == orig[0]);
    for (len = 0; len < dmax && od[len]; len++)
        ;
    if (dmax == 0) {
        assert(rc == ESZEROL);
    } else if (dmax == 1 || len == 0) {
        assert(rc == EOK);
        assert(dest[0] == '\0');
        for (i = 1; i < dmax; i++)
            assert(dest[i] == od[i]);
    } else if (len == dmax) {
        assert(rc == ESUNTERM);
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
    } else {
        assert(rc == EOK);
        for (lead = 0; od[lead] == ' ' || od[lead] == '\t'; lead++)
            ;
        for (end = len;
             end > lead && (od[end - 1] == ' ' || od[end - 1] == '\t'); end--)
            ;
        for (i = 0; i < end - lead; i++)
            assert(dest[i] == od[lead + i]);
        for (; i <= len; i++)
            assert(dest[i] == '\0');
        for (; i < dmax; i++)
            assert(dest[i] == od[i]);
    }
    for (i = dmax; i < sizeof(buf) - 1; i++)
        assert(dest[i] == od[i]);
    return 0;
}
