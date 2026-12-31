/* libFuzzer harness for strchr_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char *dest = fuzz_str(&in, dsz, fuzz_bool(&in));
    const char *d = dest;
    char *res = (char *)"x";
    char **resultp = &res;
    int ch;
    errno_t rc;

    fuzz_init();
    /* dest is read up to its NUL or dmax */
    if (mode == 0)
        d = NULL;
    else if (mode == 1)
        resultp = NULL;
    if (mode == 2)
        ch = 256 + fuzz_u8(&in); /* rejected */
    else if (mode == 3)
        ch = -1 - (int)(fuzz_u8(&in) & 0x7f); /* as (char)ch */
    else
        ch = (unsigned char)fuzz_char(&in);

    rc = strchr_s(d, dmax, ch, resultp);

    if (!resultp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!d) {
        FUZZ_ASSERT(rc == ESNULLP && res == NULL);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL && res == NULL);
    } else if (dmax > RSIZE_MAX_STR || ch > 255) {
        FUZZ_ASSERT(rc == ESLEMAX && res == NULL);
    } else {
        /* the first ch within dest[0, dmax), the NUL included */
        const char *expect = NULL;
        size_t i;
        for (i = 0; i < dmax; i++) {
            if (d[i] == (char)ch) {
                expect = d + i;
                break;
            }
            if (!d[i])
                break;
        }
        FUZZ_ASSERT(rc == (expect ? EOK : ESNOTFND));
        FUZZ_ASSERT(res == expect);
        if (strnlen(d, dmax) < dmax)
            FUZZ_ASSERT(expect == strchr(d, ch));
    }

    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
