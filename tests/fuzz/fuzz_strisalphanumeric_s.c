/* libFuzzer harness for strisalphanumeric_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"
#include <ctype.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char *dest = fuzz_str(&in, dsz, fuzz_bool(&in));
    const char *d = dest;
    size_t i, len;
    bool ok;

    fuzz_init();
    /* dest is read up to its NUL or dmax */
    if (mode == 0)
        d = NULL;
    else if (mode == 1 && dsz)
        memset(dest, 'a', dsz - 1); /* all in the class */

    ok = strisalphanumeric_s(d, dmax);

    if (!d || dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(!ok);
    } else {
        /* a non-empty string of [0-9a-zA-Z] up to dmax */
        len = strnlen(d, dmax);
        for (i = 0; i < len; i++)
            if (!(isalnum((unsigned char)d[i])))
                break;
        FUZZ_ASSERT(ok == (len && i == len));
    }

    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
