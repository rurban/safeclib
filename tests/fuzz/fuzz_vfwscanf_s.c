/* libFuzzer harness for vfwscanf_s on a file with the input, with formats and
   checks from fuzz_scanf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_scanf.h"

#ifndef SAFECLIB_DISABLE_WCHAR
static int vcall(FILE *stream, const wchar_t *fmt, ...) {
    va_list ap;
    int rc;
    va_start(ap, fmt);
    rc = vfwscanf_s(stream, fmt, ap);
    va_end(ap);
    return rc;
}

#define CALL(...) vcall(stream, fmt, ##__VA_ARGS__)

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
