/* libFuzzer harness for swscanf_s on the wide string input, with formats and
   checks from fuzz_scanf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_scanf.h"

#ifndef SAFECLIB_DISABLE_WCHAR
#define CALL(...) swscanf_s(src, fmt, ##__VA_ARGS__)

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
