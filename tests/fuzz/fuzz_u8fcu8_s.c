/* libFuzzer harness for u8fcu8_s, see fuzz.h and u8a_fcu8_run() in
   fuzz_u8a.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"

#ifdef SAFECLIB_ENABLE_U8
static errno_t call(char8_t *dest, rsize_t dmax, const char8_t *src,
                    rsize_t slen, char8_t **substring) {
    return u8fcu8_s((char8_t *)dest, dmax, (const char8_t *)src, slen,
                    (char8_t **)substring);
}
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    u8a_fcu8_run(data, size, call);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
