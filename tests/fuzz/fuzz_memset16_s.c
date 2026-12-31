/* libFuzzer harness for memset16_s, see fuzz_memlib.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_memlib.h"

#ifndef SAFECLIB_DISABLE_EXTENSIONS
static errno_t call(void *dest, rsize_t dmax, uint32_t value, rsize_t n) {
    return memset16_s((uint16_t *)dest, dmax, (uint16_t)value, n);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return fuzz_mem_set(data, size, 2, call);
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
