/* libFuzzer harness for wcsicmp_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"
#include <ctype.h>

#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
/* all chars before the first NUL within n are ASCII */
static int fuzz_wascii(const wchar_t *s, size_t n) {
    size_t i;
    for (i = 0; i < n && s[i]; i++)
        if ((uint32_t)s[i] >= 128)
            return 0;
    return 1;
}

/* compares the ASCII strings d and s, of max dmax and smax chars,
   lowercased */
static int fuzz_wasciicmp(const wchar_t *d, size_t dmax, const wchar_t *s,
                          size_t smax) {
    size_t i;
    for (i = 0;; i++) {
        int dc = i < dmax ? tolower((int)d[i]) : 0;
        int sc = i < smax ? tolower((int)s[i]) : 0;
        if (dc != sc)
            return dc < sc ? -1 : 1;
        if (!dc)
            return 0;
    }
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
    case 5:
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

    rc = wcsicmp_s(d, dmax, s, smax, resultp);

    if (!resultp) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(result == 12345);
    } else if (!d || !s) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0 || smax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
    } else if (dmax > RSIZE_MAX_WSTR || smax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
    } else if (fuzz_wbeyond(d, dmax) || fuzz_wbeyond(s, smax)) {
        /* wcsfc_s() rejects code points beyond Unicode */
        FUZZ_ASSERT(rc == ESLEMAX);
    } else {
        int rev = 12345;
        FUZZ_ASSERT(rc == EOK);
        if (s == d || mode == 4 || mode == 5)
            FUZZ_ASSERT(result == 0);
        if (fuzz_wascii(d, dmax) && fuzz_wascii(s, smax))
            FUZZ_ASSERT(fuzz_sgn(result) == fuzz_wasciicmp(d, dmax, s, smax));
        /* antisymmetric */
        FUZZ_ASSERT(wcsicmp_s(s, smax, d, dmax, &rev) == EOK);
        FUZZ_ASSERT(fuzz_sgn(rev) == -fuzz_sgn(result));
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
