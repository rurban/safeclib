/* libFuzzer harness for wcsnatcmp_s and wcsnaticmp_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"

#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
/* any digit or space before the first NUL within n */
static int fuzz_wnat(const wchar_t *s, size_t n) {
    size_t i;
    for (i = 0; i < n && s[i]; i++)
        if (iswdigit((wint_t)s[i]) || iswspace((wint_t)s[i]))
            return 1;
    return 0;
}
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    rsize_t smax = fuzz_dmax(&in, ssz, RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 8);
    const int fold = fuzz_bool(&in);
    /* both may be unterminated: they are not read past dmax/smax */
    wchar_t *dest = fuzz_wcs(&in, dsz, fuzz_bool(&in));
    wchar_t *sbuf = fuzz_wcs(&in, ssz, fuzz_bool(&in));
    wchar_t *dorig, *sorig;
    const wchar_t *d = dest;
    const wchar_t *s = sbuf;
    int result = 12345;
    int *resultp = &result;
    errno_t rc;
    size_t i;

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
    case 4: /* the ASCII and Latin-1 case flipped dest */
        free(sbuf);
        sbuf = (wchar_t *)fuzz_dup(dest, FUZZ_WSZ(dsz));
        for (i = 0; i < dsz; i++)
            sbuf[i] = fuzz_wflip(sbuf[i]);
        s = sbuf;
        ssz = dsz;
        smax = dmax;
        break;
    default:
        break;
    }
    dorig = fuzz_dup(dest, FUZZ_WSZ(dsz));
    sorig = fuzz_dup(sbuf, FUZZ_WSZ(ssz));

    if (fold)
        rc = wcsnaticmp_s(d, dmax, s, smax, resultp);
    else
        rc = wcsnatcmp_s(d, dmax, s, smax, resultp);

    if (!resultp) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(result == 12345);
    } else if (!d || !s) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0 || smax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
    } else if (dmax > RSIZE_MAX_WSTR || smax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
    } else if (fold && (fuzz_wbeyond(d, dmax) || fuzz_wbeyond(s, smax))) {
        /* wcsfc_s() rejects code points beyond Unicode */
        FUZZ_ASSERT(rc == ESLEMAX);
    } else {
        const int dterm = fuzz_wcsnlen(d, dmax) < dmax;
        const int sterm = fuzz_wcsnlen(s, smax) < smax;
        /* only reaching the end of an unterminated src is an error. An
           unterminated dest ends at dmax. The folded copies are terminated */
        if (fold || sterm)
            FUZZ_ASSERT(rc == EOK);
        else
            FUZZ_ASSERT(rc == EOK || rc == ESUNTERM);
        if (rc == EOK) {
            if (s == d)
                FUZZ_ASSERT(result == 0);
            if (fold && mode == 4)
                FUZZ_ASSERT(result == 0);
            if (!fold && dterm && sterm && !fuzz_wnat(d, dmax) &&
                !fuzz_wnat(s, smax))
                FUZZ_ASSERT(fuzz_sgn(result) == fuzz_sgn(wcscmp(d, s)));
            if (dterm && sterm) {
                /* antisymmetric */
                int rev = 12345;
                errno_t rc2 = fold ? wcsnaticmp_s(s, smax, d, dmax, &rev)
                                   : wcsnatcmp_s(s, smax, d, dmax, &rev);
                FUZZ_ASSERT(rc2 == EOK);
                FUZZ_ASSERT(fuzz_sgn(rev) == -fuzz_sgn(result));
            }
        }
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
