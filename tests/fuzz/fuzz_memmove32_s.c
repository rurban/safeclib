/* libFuzzer harness for memmove32_s, see fuzz_memlib.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_memlib.h"

#ifndef SAFECLIB_DISABLE_EXTENSIONS
static errno_t call(void *dest, rsize_t dmax, const void *src, rsize_t slen) {
    return memmove32_s((uint32_t *)dest, dmax, (const uint32_t *)src, slen);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return fuzz_mem_copy(data, size, 4, 0, call);
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
