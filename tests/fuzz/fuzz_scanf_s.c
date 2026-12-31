/* libFuzzer harness for scanf_s on stdin reopened to a file with the input,
   with formats and checks from fuzz_scanf.h. SPDX-License-Identifier: MIT */
#include "fuzz_scanf.h"

#define CALL(...) scanf_s(fmt, ##__VA_ARGS__)

static int call(scan_fmt *f, FILE *stream, const char *fmt) {
    int rc = EOF;
    (void)stream;
    SCAN_DISPATCH(f, rc, CALL)
    return rc;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return scan_fuzz_file(data, size, call, 1);
}
