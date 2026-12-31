/* libFuzzer harness for wcsnlen_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_wchar.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_WCHAR
    fuzz_in in = {data, size};
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t smax = fuzz_dmax(&in, ssz, RSIZE_MAX_WSTR);
    int isnull = fuzz_op(&in, 8) == 0;
    wchar_t *buf = fuzz_wcs(&in, ssz, fuzz_bool(&in));
    wchar_t *orig = (wchar_t *)fuzz_dup(buf, ssz * sizeof(wchar_t));
    const wchar_t *str = isnull ? NULL : buf;
    rsize_t len;

    fuzz_wchar_init();
    len = wcsnlen_s(str, smax);

    if (!str || smax == 0 || smax > RSIZE_MAX_WSTR)
        FUZZ_ASSERT(len == 0);
    else
        FUZZ_ASSERT(len == wcsnlen(buf, smax));
    FUZZ_WUNCHANGED(orig, buf, 0, ssz);

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
