/* libFuzzer harness for timingsafe_memcmp, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

#ifndef SAFECLIB_DISABLE_EXTENSIONS
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 8);
    size_t sz = fuzz_size(&in, FUZZ_MAX_SIZE);
    uint8_t *buf1 = fuzz_mem(&in, sz);
    uint8_t *buf2 = fuzz_mem(&in, sz);
    uint8_t *orig1, *orig2;
    const uint8_t *b1 = buf1, *b2 = buf2;
    size_t n;
    int rc, exp;

    fuzz_init();
    switch (fuzz_op(&in, 8)) {
    case 0:
        n = RSIZE_MAX_MEM + 1;
        break;
    case 1:
        n = (size_t)-1;
        break;
    default:
        n = fuzz_index(&in, sz + 1);
        break;
    }
    /* mostly equal, maybe with one byte changed, so that the result
       depends on a single byte */
    if (fuzz_op(&in, 4)) {
        memcpy(buf2, buf1, sz);
        if (sz && fuzz_bool(&in))
            buf2[fuzz_index(&in, sz)] ^= (uint8_t)(1 + fuzz_u8(&in) % 255);
    }
    orig1 = (uint8_t *)fuzz_dup(buf1, sz);
    orig2 = (uint8_t *)fuzz_dup(buf2, sz);
    if (mode == 0)
        b1 = NULL;
    else if (mode == 1)
        b2 = NULL;
    else if (mode == 2)
        b2 = b1;

    if (!b1 || !b2)
        exp = -ESNULLP;
    else if (n > RSIZE_MAX_MEM)
        exp = -ESLEMAX;
    else {
        exp = memcmp(b1, b2, n);
        exp = (exp > 0) - (exp < 0);
    }

    rc = timingsafe_memcmp(b1, b2, n);

    FUZZ_ASSERT(rc == exp);
    FUZZ_ASSERT(!memcmp(buf1, orig1, sz));
    FUZZ_ASSERT(!memcmp(buf2, orig2, sz));

    free(orig2);
    free(orig1);
    free(buf2);
    free(buf1);
    return 0;
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
