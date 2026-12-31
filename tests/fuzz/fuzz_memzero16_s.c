/* libFuzzer harness for memzero16_s, see fuzz_memlib.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_memlib.h"

#ifndef SAFECLIB_DISABLE_EXTENSIONS
static errno_t call(void *dest, rsize_t len) {
    return memzero16_s((uint16_t *)dest, len);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return fuzz_mem_zero(data, size, 2, call);
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
