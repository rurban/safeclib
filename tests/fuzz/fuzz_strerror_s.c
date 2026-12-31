/* libFuzzer harness for strerror_s, see fuzz.h. Also with a known dest
   size, where dmax beyond it must be rejected.
   SPDX-License-Identifier: MIT */
#include "fuzz_strcore.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 6);
    errno_t errnum = fuzz_errnum(&in);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *orig = fuzz_dup(buf, dsz);
    char *dest = buf;
    const char *msg;
    size_t len, off;
    errno_t rc;

    fuzz_init();
    if (mode == 0)
        dest = NULL;
    if (mode == 1) {
        /* known dest size, dmax may exceed it */
        if (dmax <= RSIZE_MAX_STR)
            dmax += fuzz_size(&in, 4);
        rc = _strerror_s_chk(dest, dmax, errnum, dsz);
    } else {
        rc = strerror_s(dest, dmax, errnum);
    }
    msg = fuzz_errmsg(errnum);
    len = strlen(msg);

    if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (dmax > RSIZE_MAX_STR || (mode == 1 && dmax > dsz)) {
        FUZZ_ASSERT(rc == (dmax > RSIZE_MAX_STR ? ESLEMAX : EOVERFLOW));
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else {
        if (len < dmax) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(!memcmp(dest, msg, len));
#ifdef SAFECLIB_STR_NULL_SLACK
            for (off = len; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
#else
            FUZZ_ASSERT(dest[len] == '\0');
#endif
        } else if (dmax > 3) {
            /* truncated with "..." */
            FUZZ_ASSERT(rc == ESNOSPC);
            FUZZ_ASSERT(!memcmp(dest, msg, dmax - 4));
            FUZZ_ASSERT(!memcmp(dest + dmax - 4, "...", 4));
        } else {
            FUZZ_ASSERT(rc == ESLEMIN);
            for (off = 0; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
        }
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    }

    free(orig);
    free(buf);
    return 0;
}
