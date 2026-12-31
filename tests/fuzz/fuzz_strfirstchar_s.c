/* libFuzzer harness for strfirstchar_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char c = fuzz_char(&in);
    char *dest = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *d = dest;
    char *first = (char *)"x";
    char **firstp = &first;
    errno_t rc;

    fuzz_init();
    /* dest is read up to its NUL or dmax */
    if (mode == 0)
        d = NULL;
    else if (mode == 1)
        firstp = NULL;

    rc = strfirstchar_s(d, dmax, c, firstp);

    if (!firstp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!d) {
        FUZZ_ASSERT(rc == ESNULLP && first == NULL);
    } else if (dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (dmax ? ESLEMAX : ESZEROL) && first == NULL);
    } else {
        /* the first c before the NUL within dmax, never the NUL */
        char *expect = NULL;
        size_t i;
        for (i = 0; i < dmax && d[i]; i++) {
            if (d[i] == c) {
                expect = d + i;
                break;
            }
        }
        FUZZ_ASSERT(rc == (expect ? EOK : ESNOTFND));
        FUZZ_ASSERT(first == expect);
        if (c && strnlen(d, dmax) < dmax)
            FUZZ_ASSERT(expect == strchr(d, c));
    }

    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
