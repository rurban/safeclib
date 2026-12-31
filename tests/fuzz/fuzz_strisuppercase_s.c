/* libFuzzer harness for strisuppercase_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    int upper = fuzz_bool(&in);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *orig;
    const char *dest = buf;
    size_t i;
    bool ok;

    fuzz_init();
    if (upper) {
        /* mostly A-Z, sometimes a neighbour, a lowercase char or NUL */
        static const char other[] = "@[az\0";
        for (i = 0; i < dsz; i++) {
            uint8_t c = (uint8_t)buf[i];
            buf[i] = c < 0xf0 ? (char)('A' + c % 26) : other[c % 5];
        }
    }
    orig = fuzz_dup(buf, dsz);
    if (mode == 0)
        dest = NULL;

    ok = strisuppercase_s(dest, dmax);

    if (!dest || dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(!ok);
    } else {
        int model = dest[0] != '\0';
        for (i = 0; i < dmax && dest[i]; i++)
            if (dest[i] < 'A' || dest[i] > 'Z')
                model = 0;
        FUZZ_ASSERT(ok == model);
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
