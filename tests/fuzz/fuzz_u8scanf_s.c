/* libFuzzer harness for u8scanf_s on stdin reopened to a file with the input,
   with formats and checks from fuzz_scanf.h. SPDX-License-Identifier: MIT */
#include "fuzz_scanf.h"
#ifdef SAFECLIB_ENABLE_U8
#include "safe_u8_lib.h"
#endif

#ifdef SAFECLIB_ENABLE_U8
#define CALL(...) u8scanf_s(fmt, ##__VA_ARGS__)

static int call(scan_fmt *f, FILE *stream, const char *fmt) {
    int rc = EOF;
    (void)stream;
    SCAN_DISPATCH(f, rc, CALL)
    return rc;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return scan_fuzz_file(data, size, call, 1);
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
