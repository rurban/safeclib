/* memzero32_s: nondet dest, NULL, len in uint32_t's <= 3 or beyond
   RSIZE_MAX_MEM32; len elements zeroed, the errors, and nothing else
   written. */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#include "extmem/memzero32_s.c"

int main(void) {
    uint32_t dest[3];
    uint32_t orig[3];
    uint32_t *dp = NONDET_BOOL(1) ? dest : NULL;
    rsize_t len = NONDET_UINT(2);
    size_t i, cnt = 0;
    errno_t rc;

    NONDET_ARRAY(dest, {1, 2, 3});
    ASSUME(len <= 3 || len > RSIZE_MAX_MEM32);
    memcpy(orig, dest, sizeof(dest));

    rc = memzero32_s(dp, len);

    if (!dp) {
        assert(rc == ESNULLP);
    } else if (len > RSIZE_MAX_MEM32) {
        assert(rc == ESLEMAX);
    } else if (len == 0) {
        assert(rc == ESZEROL);
    } else {
        assert(rc == EOK);
        cnt = len;
    }
    for (i = 0; i < 3; i++)
        assert(dest[i] == (i < cnt ? 0 : orig[i]));
    return 0;
}
