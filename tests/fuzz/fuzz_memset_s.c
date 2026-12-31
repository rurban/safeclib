/* libFuzzer harness for memset_s, see fuzz_memlib.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_memlib.h"

static errno_t call(void *dest, rsize_t dmax, uint32_t value, rsize_t n) {
    return memset_s(dest, dmax, (int)value, n);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return fuzz_mem_set(data, size, 1, call);
}
