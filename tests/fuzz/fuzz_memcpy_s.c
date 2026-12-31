/* libFuzzer harness for memcpy_s, see fuzz_memlib.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_memlib.h"

static errno_t call(void *dest, rsize_t dmax, const void *src, rsize_t slen) {
    return memcpy_s(dest, dmax, src, slen);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return fuzz_mem_copy(data, size, 1, 1, call);
}
