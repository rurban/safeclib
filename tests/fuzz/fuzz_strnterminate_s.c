/* libFuzzer harness for strnterminate_s, see fuzz.h.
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
    rsize_t len;

    fuzz_init();
    if (mode == 0)
        dest = NULL;

    len = strnterminate_s(dest, dmax);

    if (!dest || dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(len == 0);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
    } else {
        /* the string, cut to dmax - 1 chars and terminated */
        size_t model = strnlen(orig, dmax - 1);
        FUZZ_ASSERT(len == model);
        FUZZ_ASSERT(dest[len] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, len);
        FUZZ_ASSERT_UNCHANGED(orig, buf, len + 1, dsz);
    }

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
