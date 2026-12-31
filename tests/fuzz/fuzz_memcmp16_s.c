/* libFuzzer harness for memcmp16_s, see fuzz_memlib.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_memlib.h"

#ifndef SAFECLIB_DISABLE_EXTENSIONS
static errno_t call(const void *dest, rsize_t dlen, const void *src,
                    rsize_t slen, int *diff) {
    return memcmp16_s((const uint16_t *)dest, dlen, (const uint16_t *)src, slen,
                      diff);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return fuzz_mem_cmp(data, size, 2, 1, call);
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
