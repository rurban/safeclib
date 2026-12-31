/* libFuzzer harness for vu8sscanf_s on the UTF-8 string input, with formats and
   checks from fuzz_scanf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_scanf.h"
#ifdef SAFECLIB_ENABLE_U8
#include "safe_u8_lib.h"
#endif

#ifdef SAFECLIB_ENABLE_U8
static int vcall(const char *src, const char *fmt, ...) {
    va_list ap;
    int rc;
    va_start(ap, fmt);
    rc = vu8sscanf_s((const char8_t *)src, fmt, ap);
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
    return scan_fuzz_str(data, size, call, 1);
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
