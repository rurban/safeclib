/* libFuzzer harness for fwprintf_s, see fuzz.h and fuzz_printf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_printf.h"

#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_IO)
#define PF_CALL(...) fwprintf_s(stream, fmt, __VA_ARGS__)

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 16);
    FILE *f;
    FILE *stream;
    const wchar_t *fmt;
    pf_gen g;
    int ret = 0;

    pf_init();
    pf_gen_init(&in, &g, PF_WIDE | PF_LIBC | PF_STREAM);
    f = pf_stream(0);
    stream = mode == 0 ? NULL : f;
    fmt = mode == 1 ? NULL : g.wfmt;
    PF_DISPATCH(ret, g.u[0], g.u[1]);
    pf_check_wstream(&g, f, mode <= 1, ret);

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
