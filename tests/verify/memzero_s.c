/* memzero_s: nondet dest, NULL, len in uint8_t's <= 4 or beyond RSIZE_MAX_MEM;
   len elements zeroed, the errors, and nothing else written. The model checker
   has no explicit_bzero, so it verifies the mem_prim_set fallback. */
#include "verify.h"
#include "mem/mem_primitives_lib.c"
#ifdef VERIFY_NONDET
#undef HAVE_EXPLICIT_BZERO
#endif
#include "extmem/memzero_s.c"

int main(void) {
    uint8_t dest[4];
    uint8_t orig[4];
    uint8_t *dp = NONDET_BOOL(1) ? dest : NULL;
    rsize_t len = NONDET_UINT(2);
    size_t i, cnt = 0;
    errno_t rc;

    NONDET_ARRAY(dest, {1, 2, 3});
    ASSUME(len <= 4 || len > RSIZE_MAX_MEM);
    memcpy(orig, dest, sizeof(dest));

    rc = memzero_s(dp, len);

    if (!dp) {
        assert(rc == ESNULLP);
    } else if (len > RSIZE_MAX_MEM) {
        assert(rc == ESLEMAX);
    } else if (len == 0) {
        assert(rc == ESZEROL);
    } else {
        assert(rc == EOK);
        cnt = len;
    }
    for (i = 0; i < 4; i++)
        assert(dest[i] == (i < cnt ? 0 : orig[i]));
    return 0;
}
