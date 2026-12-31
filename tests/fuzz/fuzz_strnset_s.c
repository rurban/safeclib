/* libFuzzer harness for strnset_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    int value = (uint8_t)fuzz_char(&in);
    rsize_t n = fuzz_size(&in, FUZZ_MAX_SIZE);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *orig = fuzz_dup(buf, dsz);
    char *dest = buf;
    size_t i;
    errno_t rc;

    fuzz_init();
    if (mode == 0)
        dest = NULL;
    else if (mode == 1)
        value = fuzz_bool(&in) ? 256 : -1;
    else if (dmax <= RSIZE_MAX_STR && n > dmax && mode != 2)
        n = n % (dmax + 1); /* mostly n <= dmax */

    rc = strnset_s(dest, dmax, value, n);

    if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
    } else if (dmax > RSIZE_MAX_STR || (unsigned)value > 255) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
    } else if (n > dmax) {
        FUZZ_ASSERT(rc == ESNOSPC);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
    } else {
        size_t len = strnlen(orig, dmax);
        size_t k = n < len ? n : len;
        FUZZ_ASSERT(rc == EOK);
        for (i = 0; i < k; i++)
            FUZZ_ASSERT(dest[i] == (char)value);
#ifdef SAFECLIB_STR_NULL_SLACK
        /* the slack after the reached terminator is cleared */
        if (k == len) {
            for (i = len; i < dmax; i++)
                FUZZ_ASSERT(dest[i] == '\0');
        } else
#endif
            FUZZ_ASSERT_UNCHANGED(orig, buf, k, dmax);
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
    }

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
