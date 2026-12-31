/* libFuzzer harness for vu8snprintf_s, see fuzz.h and fuzz_printf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_printf.h"

#ifdef SAFECLIB_ENABLE_U8
static int call(char *dest, rsize_t dmax, const char *fmt, ...) {
    va_list ap;
    int ret;
    va_start(ap, fmt);
    ret = vu8snprintf_s((char8_t *)dest, dmax, fmt, ap);
    va_end(ap);
    return ret;
}
#define PF_CALL(...) call(dest, dmax, fmt, __VA_ARGS__)

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 16);
    char *buf = fuzz_str(&in, dsz, 0);
    char *orig = fuzz_dup(buf, dsz);
    char *dest = mode == 0 ? NULL : buf;
    const char *fmt;
    pf_gen g;
    int ret = 0;

    pf_init();
    pf_gen_init(&in, &g, 0);
    fmt = mode == 1 ? NULL : g.fmt;
    PF_DISPATCH(ret, g.u[0], g.u[1]);
    pf_check_str(&g, 0, dest, fmt, dmax, buf, orig, dsz, ret);

    pf_gen_free(&g);
    free(orig);
    free(buf);
    return 0;
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
