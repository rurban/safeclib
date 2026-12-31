/* wmemmove_s: nondet dest, src, NULL pointers, dlen <= the size of dest or
   beyond RSIZE_MAX_WMEM, any count; the copy, the errors with the clearing
   of dlen wide chars, and nothing else written. The src NULL and count
   errors clear BOS(dest) bytes when the object size of dest is known in
   wmemmove_s (as with esbmc), else dlen wide chars.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "wchar/wmemmove_s.c"

int main(void) {
    wchar_t dest[3];
    wchar_t src[3];
    wchar_t orig[3];
    wchar_t *dp = NONDET_BOOL(1) ? dest : NULL;
    const wchar_t *sp = NONDET_BOOL(1) ? src : NULL;
    rsize_t dlen = NONDET_UINT(3);
    rsize_t count = NONDET_UINT(2);
    size_t i, written = 0;
    int cleared = 0;
    errno_t rc;

    NONDET_ARRAY(dest, {1, 2, 3});
    NONDET_ARRAY(src, {L'a', 0x10ffff, -1});
    ASSUME(dlen <= 3 || dlen > RSIZE_MAX_WMEM);
    /* src is read only when count <= dlen */
    ASSUME(count <= 3 || count > dlen);
    memcpy(orig, dest, sizeof(dest));

    rc = wmemmove_s(dp, dlen, sp, count);

    if (count == 0) {
        assert(rc == EOK);
    } else if (!dp) {
        assert(rc == ESNULLP);
    } else if (dlen == 0) {
        assert(rc == ESZEROL);
    } else if (dlen > RSIZE_MAX_WMEM) {
        assert(rc == ESLEMAX);
    } else if (!sp || count > dlen) {
        assert(rc == (!sp                      ? ESNULLP
                      : count > RSIZE_MAX_WMEM ? ESLEMAX
                                               : ESNOSPC));
        for (i = 0; i < dlen; i++)
            assert(dest[i] == 0);
        written = dlen;
        cleared = 1;
    } else {
        assert(rc == EOK);
        for (i = 0; i < count; i++)
            assert(dest[i] == src[i]);
        written = count;
    }
    for (i = written; i < 3; i++)
        assert(dest[i] == orig[i] || (cleared && dest[i] == 0));
    return 0;
}
