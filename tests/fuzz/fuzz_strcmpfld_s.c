/* libFuzzer harness for strcmpfld_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    /* both fields are read for dmax chars, NULs included */
    size_t ssz = dmax <= dsz ? dmax : fuzz_size(&in, FUZZ_MAX_SIZE);
    unsigned mode = fuzz_op(&in, 8);
    char *dest = fuzz_str(&in, dsz, 0);
    char *src = fuzz_str(&in, ssz, 0);
    const char *d = dest, *s = src;
    int result = -1;
    int *resultp = &result;
    errno_t rc;

    fuzz_init();
    if (mode == 0)
        d = NULL;
    else if (mode == 1)
        s = NULL;
    else if (mode == 2)
        resultp = NULL;
    else if (mode == 3 && dmax <= dsz)
        memcpy(src, dest, dmax); /* equal fields */

    rc = strcmpfld_s(d, dmax, s, resultp);

    if (!resultp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!d || !s) {
        FUZZ_ASSERT(rc == ESNULLP && result == 0);
    } else if (dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (dmax ? ESLEMAX : ESZEROL) && result == 0);
    } else {
        size_t i = 0;
        int expect = 0;
        /* the difference of the first differing (plain) chars */
        while (i < dmax && d[i] == s[i])
            i++;
        if (i < dmax)
            expect = d[i] - s[i];
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(result == expect);
        FUZZ_ASSERT(!result == !memcmp(d, s, dmax));
    }

    free(src);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
