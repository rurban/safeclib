/* libFuzzer harness for printf_s, see fuzz.h and fuzz_printf.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_printf.h"

#define PF_CALL(...) printf_s(fmt, __VA_ARGS__)

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 16);
    FILE *f;
    const char *fmt;
    pf_gen g;
    int ret = 0;

    pf_init();
    pf_gen_init(&in, &g, PF_STREAM);
    f = pf_stream(1);
    fmt = mode == 0 ? NULL : g.fmt;
    PF_DISPATCH(ret, g.u[0], g.u[1]);
    pf_check_stream(&g, PF_SAFEC, f, mode == 0, ret);

    pf_gen_free(&g);
    return 0;
}
