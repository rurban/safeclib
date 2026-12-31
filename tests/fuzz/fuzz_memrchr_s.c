/* libFuzzer harness for memrchr_s, see fuzz_memlib.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_memlib.h"

#ifndef SAFECLIB_DISABLE_EXTENSIONS
static errno_t call(const void *dest, rsize_t dmax, int ch, void **resultp) {
    return memrchr_s(dest, dmax, ch, resultp);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return fuzz_mem_chr(data, size, 1, call);
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
