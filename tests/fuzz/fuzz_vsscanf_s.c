/* libFuzzer harness for vsscanf_s on the string input, with formats and
   checks from fuzz_scanf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_scanf.h"

static int vcall(const char *src, const char *fmt, ...) {
    va_list ap;
    int rc;
    va_start(ap, fmt);
    rc = vsscanf_s(src, fmt, ap);
    va_end(ap);
    return rc;
}

#define CALL(...) vcall(src, fmt, ##__VA_ARGS__)

static int call(scan_fmt *f, const char *src, const char *fmt) {
    int rc = EOF;
    SCAN_DISPATCH(f, rc, CALL)
    return rc;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return scan_fuzz_str(data, size, call, 0);
}
