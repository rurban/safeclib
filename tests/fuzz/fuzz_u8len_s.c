/* libFuzzer harness for u8len_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 8);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    char8_t *str;
    rsize_t len;

    fuzz_init();
    if (mode == 0) {
        FUZZ_ASSERT(u8len_s(NULL) == 0);
        return 0;
    }
    if (mode == 1) {
        /* a long string: at most RSIZE_MAX_STR bytes are read, also when
           there is no NUL within them */
        size_t n = RSIZE_MAX_STR - FUZZ_MAX_SIZE + ssz * 2;
        size_t nul = fuzz_index(&in, n + 1);
        if (nul >= n && n < RSIZE_MAX_STR)
            nul = n - 1; /* terminated within n */
        str = (char8_t *)malloc(n);
        if (!str)
            abort();
        memset(str, 'a', n);
        if (nul < n)
            str[nul] = '\0';
        len = u8len_s(str);
        FUZZ_ASSERT(len == (nul < RSIZE_MAX_STR ? nul : RSIZE_MAX_STR));
        free(str);
        return 0;
    }
    /* a string, any bytes */
    str = fuzz_u8text(&in, ssz ? ssz : 1, 1, 1);
    len = u8len_s(str);
    FUZZ_ASSERT(len == strlen((const char *)str));
    free(str);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
