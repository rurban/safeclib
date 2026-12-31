/* libFuzzer harness for strrchr_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    int ch = (uint8_t)fuzz_char(&in);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *orig = fuzz_dup(buf, dsz);
    const char *dest = buf;
    char *result = buf;
    char **resultp = &result;
    errno_t rc;

    fuzz_init();
    if (mode == 0)
        dest = NULL;
    else if (mode == 1)
        resultp = NULL;
    else if (mode == 2)
        ch = fuzz_bool(&in) ? 256 : (signed char)ch; /* (char)ch searched */

    rc = strrchr_s(dest, dmax, ch, resultp);

    if (!resultp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(result == NULL);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(result == NULL);
    } else if (dmax > RSIZE_MAX_STR || ch > 255) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(result == NULL);
    } else {
        size_t len = strnlen(dest, dmax);
        if (!len) {
            FUZZ_ASSERT(rc == ESZEROL);
            FUZZ_ASSERT(result == NULL);
        } else if (len < dmax) {
            /* terminated: libc strrchr, the NUL can be found */
            const char *p = strrchr(dest, ch);
            FUZZ_ASSERT(rc == (p ? EOK : ESNOTFND));
            FUZZ_ASSERT(result == p);
        } else {
            /* unterminated: the last of the dmax chars */
            const char *p = NULL;
            size_t i;
            for (i = 0; i < dmax; i++)
                if (dest[i] == (char)ch)
                    p = dest + i;
            FUZZ_ASSERT(rc == (p ? EOK : ESNOTFND));
            FUZZ_ASSERT(result == p);
        }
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
