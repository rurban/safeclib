/* libFuzzer harness for strlastchar_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char c = fuzz_char(&in);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *orig = fuzz_dup(buf, dsz);
    char *dest = buf;
    char *last = buf;
    char **lastp = &last;
    errno_t rc;

    fuzz_init();
    if (mode == 0)
        dest = NULL;
    else if (mode == 1)
        lastp = NULL;

    rc = strlastchar_s(dest, dmax, c, lastp);

    if (!lastp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(last == NULL);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(last == NULL);
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(last == NULL);
    } else {
        char *model = NULL;
        size_t i;
        for (i = 0; i < dmax && dest[i]; i++)
            if (dest[i] == c)
                model = dest + i;
        FUZZ_ASSERT(rc == (model ? EOK : ESNOTFND));
        FUZZ_ASSERT(last == model);
    }
    FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
