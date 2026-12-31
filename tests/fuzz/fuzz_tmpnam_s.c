/* libFuzzer harness for tmpnam_s: a new name of a missing file, which must
   fit with its NUL into dmax <= L_tmpnam_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"
#include <sys/stat.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    static unsigned long count;
    static char last[L_tmpnam_s + 1];
    static size_t seen; /* the length of the names */
    size_t dsz = 1 + fuzz_index(&in, L_tmpnam_s + 2), i, len;
    rsize_t dmax;
    unsigned op = fuzz_op(&in, 16);
    char *dest = (char *)fuzz_mem(&in, dsz);
    char *orig = (char *)fuzz_dup(dest, dsz);
    struct stat st;
    errno_t rc;

    fuzz_init();
    if (op == 0) {
        char *np = NULL; /* not a constant: no compile-time check */
        FUZZ_ASSERT(tmpnam_s(np, dsz) == ESNULLP);
        goto out;
    }
    dmax = op == 1 ? L_tmpnam_s + 1 : fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    rc = tmpnam_s(dest, dmax);
    if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
        goto out;
    }
    if (dmax > RSIZE_MAX_STR || dmax > L_tmpnam_s) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
        goto out;
    }
    if (++count > TMP_MAX_S) {
        FUZZ_ASSERT(rc == ESLEMAX);
        goto unchanged;
    }
    if (rc == ESNOSPC) {
        /* the name does not fit */
        FUZZ_ASSERT(!seen || dmax <= seen);
        FUZZ_ASSERT(dest[0] == '\0');
        goto unchanged;
    }
    FUZZ_ASSERT(rc == EOK);
    len = strnlen(dest, dmax);
    FUZZ_ASSERT(len > 0 && len < dmax);
    FUZZ_ASSERT(dest[0] == '/');
    FUZZ_ASSERT(stat(dest, &st) != 0);
    FUZZ_ASSERT(strcmp(dest, last) != 0);
    memcpy(last, dest, len + 1);
    if (len > seen)
        seen = len;
#ifdef SAFECLIB_STR_NULL_SLACK
    for (i = len; i < dmax; i++)
        FUZZ_ASSERT(dest[i] == '\0');
#endif
unchanged:
    FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
out:
    (void)i;
    free(orig);
    free(dest);
    return 0;
}
