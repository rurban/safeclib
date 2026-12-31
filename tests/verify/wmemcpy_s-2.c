/* wmemcpy_s: dest in the middle of an array, src before, at or after
   it, dlen and count within the array; ESOVRLP with dlen wide chars
   cleared for overlapping regions (dest == src is allowed), else the copy,
   and nothing else written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "wchar/wmemcpy_s.c"

int main(void) {
    wchar_t buf[3];
    wchar_t orig[3];
    const size_t doff = 1;
    size_t soff = NONDET_UINT(2);
    rsize_t dlen = NONDET_UINT(2);
    rsize_t count = NONDET_UINT(1);
    size_t i;
    errno_t rc;

    NONDET_ARRAY(buf, {1, 2, 3});
    ASSUME(soff < 3);
    ASSUME(dlen >= 1 && dlen <= 3 - doff);
    ASSUME(count >= 1 && count <= dlen && count <= 3 - soff);
    memcpy(orig, buf, sizeof(buf));

    rc = wmemcpy_s(buf + doff, dlen, buf + soff, count);

    if ((doff > soff && doff < soff + count) ||
        (doff < soff && soff < doff + dlen)) {
        assert(rc == ESOVRLP);
        for (i = 0; i < 3; i++)
            assert(buf[i] == (i >= doff && i < doff + dlen ? 0 : orig[i]));
    } else {
        assert(rc == EOK);
        for (i = 0; i < 3; i++)
            assert(buf[i] == (i >= doff && i < doff + count
                                  ? orig[soff + i - doff]
                                  : orig[i]));
    }
    return 0;
}
