/* libFuzzer harness for strtolowercase_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *orig = fuzz_dup(buf, dsz);
    char *dest = buf;
    size_t i;
    errno_t rc;

    fuzz_init();
    if (mode == 0)
        dest = NULL;

    rc = strtolowercase_s(dest, dmax);

    if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
    } else {
        /* only ASCII A-Z up to the terminator or dmax */
        size_t len = strnlen(orig, dmax);
        FUZZ_ASSERT(rc == EOK);
        for (i = 0; i < len; i++) {
            char c = orig[i];
            FUZZ_ASSERT(dest[i] ==
                        (c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c));
        }
        FUZZ_ASSERT_UNCHANGED(orig, buf, len, dsz);
    }

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
