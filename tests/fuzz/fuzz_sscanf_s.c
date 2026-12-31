/* libFuzzer harness for sscanf_s on the string input, with formats and
   checks from fuzz_scanf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_scanf.h"

#define CALL(...) sscanf_s(src, fmt, ##__VA_ARGS__)

static int call(scan_fmt *f, const char *src, const char *fmt) {
    int rc = EOF;
    SCAN_DISPATCH(f, rc, CALL)
    return rc;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return scan_fuzz_str(data, size, call, 0);
}
