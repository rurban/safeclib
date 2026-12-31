/* libFuzzer harness for vu8printf_s, see fuzz.h and fuzz_printf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_printf.h"

#ifdef SAFECLIB_ENABLE_U8
static int call(const char *fmt, ...) {
    va_list ap;
    int ret;
    va_start(ap, fmt);
    ret = vu8printf_s(fmt, ap);
    va_end(ap);
    return ret;
}
#define PF_CALL(...) call(fmt, __VA_ARGS__)

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 16);
    FILE *f;
    const char *fmt;
    pf_gen g;
    int ret = 0;

    pf_init();
    pf_gen_init(&in, &g, PF_STREAM | PF_LIBC);
    f = pf_stream(1);
    fmt = mode == 0 ? NULL : g.fmt;
    PF_DISPATCH(ret, g.u[0], g.u[1]);
    pf_check_stream(&g, PF_LIBCN, f, mode == 0, ret);

    pf_gen_free(&g);
    return 0;
}
#else
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void)data;
    (void)size;
    return 0;
}
#endif
