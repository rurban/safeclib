/* libFuzzer harness for wcsncmp_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    rsize_t smax = fuzz_dmax(&in, ssz, RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 8);
    /* count is not checked, mostly within the bounds, else huge */
    rsize_t count = fuzz_bool(&in) ? fuzz_size(&in, FUZZ_MAX_SIZE + 2)
                                   : (rsize_t)-1 - fuzz_u8(&in);
    /* both may be unterminated: they are not read past dmax/smax */
    wchar_t *dest = fuzz_wcs(&in, dsz, fuzz_bool(&in));
    wchar_t *sbuf = fuzz_wcs(&in, ssz, fuzz_bool(&in));
    wchar_t *dorig = fuzz_dup(dest, FUZZ_WSZ(dsz));
    wchar_t *sorig = fuzz_dup(sbuf, FUZZ_WSZ(ssz));
    const wchar_t *d = dest;
    const wchar_t *s = sbuf;
    int result = 12345;
    int *resultp = &result;
    errno_t rc;

    fuzz_init();
    switch (mode) {
    case 0:
        d = NULL;
        break;
    case 1:
        s = NULL;
        break;
    case 2:
        resultp = NULL;
        break;
    case 3: /* the same string */
        s = dest;
        smax = dmax;
        break;
    default:
        break;
    }

    rc = wcsncmp_s(d, dmax, s, smax, count, resultp);

    if (!resultp) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(result == 12345);
    } else if (!d || !s) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0 || smax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
    } else if (dmax > RSIZE_MAX_WSTR || smax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
    } else {
        int model = fuzz_wcmp(d, dmax, s, smax, count);
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(fuzz_sgn(result) == model);
        if (s == d || count == 0)
            FUZZ_ASSERT(result == 0);
        /* terminated within the bounds: as wcsncmp */
        if (fuzz_wcsnlen(d, dmax) < dmax && fuzz_wcsnlen(s, smax) < smax)
            FUZZ_ASSERT(fuzz_sgn(wcsncmp(d, s, count)) == model);
    }
    if (resultp && rc != EOK)
        FUZZ_ASSERT(result == 0);
    FUZZ_ASSERT(!memcmp(dest, dorig, FUZZ_WSZ(dsz)));
    FUZZ_ASSERT(!memcmp(sbuf, sorig, FUZZ_WSZ(ssz)));

    free(sorig);
    free(dorig);
    free(sbuf);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
