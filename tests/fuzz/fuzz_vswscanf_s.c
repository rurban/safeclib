/* libFuzzer harness for vswscanf_s on the wide string input, with formats and
   checks from fuzz_scanf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_scanf.h"

#ifndef SAFECLIB_DISABLE_WCHAR
static int vcall(const wchar_t *src, const wchar_t *fmt, ...) {
    va_list ap;
    int rc;
    va_start(ap, fmt);
    rc = vswscanf_s(src, fmt, ap);
    va_end(ap);
    return rc;
}

#define CALL(...) vcall(src, fmt, ##__VA_ARGS__)

static int call(scan_fmt *f, const wchar_t *src, const wchar_t *fmt) {
    int rc = EOF;
    SCAN_DISPATCH(f, rc, CALL)
    return rc;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return scan_fuzz_wstr(data, size, call);
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
