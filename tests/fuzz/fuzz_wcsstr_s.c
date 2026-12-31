/* libFuzzer harness for wcsstr_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    /* src[0] is read before slen is checked, to accept an empty src with
       slen 0 (see the @pre): src has at least 1 element */
    size_t ssz = 1 + fuzz_size(&in, 8);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    rsize_t slen = fuzz_dmax(&in, ssz, RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 8);
    /* both may be unterminated: they are not read past dmax/slen */
    wchar_t *dest = fuzz_wcs(&in, dsz, fuzz_bool(&in));
    wchar_t *sbuf = fuzz_wcs(&in, ssz, fuzz_bool(&in));
    wchar_t *dorig;
    wchar_t *sorig;
    wchar_t *d = dest;
    const wchar_t *s = sbuf;
    wchar_t *sub = (wchar_t *)&sub;
    wchar_t **subp = &sub;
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
        subp = NULL;
        break;
    case 3: /* src is a substring of dest */
        if (dsz) {
            size_t off = fuzz_index(&in, dsz);
            size_t n = fuzz_index(&in, ssz) + 1;
            if (n > dsz - off)
                n = dsz - off;
            memcpy(sbuf, dest + off, FUZZ_WSZ(n));
        }
        break;
    case 4: /* the same string */
        s = dest;
        break;
    default:
        break;
    }
    dorig = fuzz_dup(dest, FUZZ_WSZ(dsz));
    sorig = fuzz_dup(sbuf, FUZZ_WSZ(ssz));

    rc = wcsstr_s(d, dmax, s, slen, subp);

    if (!subp) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(sub == (wchar_t *)&sub);
    } else if (!d || !s) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(sub == NULL);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(sub == NULL);
    } else if (dmax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(sub == NULL);
    } else if (slen > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(sub == NULL);
    } else if (s == d || !*s) {
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(sub == d);
    } else if (slen == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(sub == NULL);
    } else {
        /* the first position within dmax, before a NUL, where the first
           min(slen, wcsnlen(src)) chars of src match within dmax */
        size_t m = fuzz_wcsnlen(s, slen);
        size_t p;
        wchar_t *model = NULL;
        for (p = 0; p < dmax && d[p]; p++) {
            if (p + m <= dmax && !memcmp(d + p, s, FUZZ_WSZ(m))) {
                model = d + p;
                break;
            }
        }
        FUZZ_ASSERT(sub == model);
        FUZZ_ASSERT(rc == (model ? EOK : ESNOTFND));
        /* terminated within the bounds: as wcsstr */
        if (fuzz_wcsnlen(d, dmax) < dmax && m < slen)
            FUZZ_ASSERT(wcsstr(d, s) == model);
    }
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
