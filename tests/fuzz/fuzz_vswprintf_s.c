/* libFuzzer harness for vswprintf_s, see fuzz.h and fuzz_printf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_printf.h"

#ifndef SAFECLIB_DISABLE_WCHAR
static int call(wchar_t *dest, rsize_t dmax, const wchar_t *fmt, ...) {
    va_list ap;
    int ret;
    va_start(ap, fmt);
    ret = vswprintf_s(dest, dmax, fmt, ap);
    va_end(ap);
    return ret;
}
#define PF_CALL(...) call(dest, dmax, fmt, __VA_ARGS__)

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 16);
    wchar_t *buf = fuzz_wcs(&in, dsz, 0);
    wchar_t *orig = (wchar_t *)fuzz_dup(buf, dsz * sizeof(wchar_t));
    wchar_t *dest = mode == 0 ? NULL : buf;
    const wchar_t *fmt;
    pf_gen g;
    int ret = 0;

    pf_init();
    pf_gen_init(&in, &g, PF_WIDE | PF_LIBC);
    fmt = mode == 1 ? NULL : g.wfmt;
    PF_DISPATCH(ret, g.u[0], g.u[1]);
    pf_check_wstr(&g, 0, RSIZE_MAX_WSTR, dest, fmt, dmax, buf, orig, dsz, ret);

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
