/* libFuzzer harness for fwscanf_s on a file with the input, with formats and
   checks from fuzz_scanf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_scanf.h"

#ifndef SAFECLIB_DISABLE_WCHAR
#define CALL(...) fwscanf_s(stream, fmt, ##__VA_ARGS__)

static int call(scan_fmt *f, FILE *stream, const wchar_t *fmt) {
    int rc = EOF;
    SCAN_DISPATCH(f, rc, CALL)
    return rc;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return scan_fuzz_wfile(data, size, call, 0);
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
