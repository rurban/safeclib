/* libFuzzer harness for u8norm_s, see fuzz.h. Checks the errors, the
   clearing, that an EOK result is valid UTF-8 with the slack cleared, equal
   to wcsnorm_s() of the decoded src, idempotent for NFD and NFC, that a
   large enough dmax always suffices, and that an illegal src is rejected.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

#ifdef SAFECLIB_ENABLE_U8
/* s up to its NUL is valid UTF-8, the number of code points or -1 */
static long u8_count(const char8_t *s, size_t n) {
    size_t i = 0;
    long k = 0;
    while (i < n && s[i]) {
        uint32_t cp;
        const int l = u8b_dec(s + i, n - i, &cp);
        if (!l)
            return -1;
        i += (size_t)l;
        k++;
    }
    return k;
}
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t ssz = 1 + fuzz_size(&in, 20);
    const unsigned mode = fuzz_op(&in, 16);
    const wcsnorm_mode_t nmode = (wcsnorm_mode_t)fuzz_op(&in, 6);
    const int haslenp = fuzz_op(&in, 8) != 0;
    const int tight = fuzz_op(&in, 3) == 0;
    char8_t *src = u8b_str(&in, ssz, 1);
    const size_t slen = strlen((const char *)src);
    const long k = u8_count(src, ssz);
    const int compat = nmode == WCSNORM_NFKD || nmode == WCSNORM_NFKC;
    /* the reference result with a large enough dest */
    const rsize_t refmax = 3 * slen + 10;
    char8_t *ref = (char8_t *)malloc(refmax);
    rsize_t reflen = 0;
    errno_t refrc;
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax;
    char8_t *buf, *orig;
    rsize_t len = 99;
    rsize_t *lenp = haslenp ? &len : NULL;
    errno_t rc;

    fuzz_init();
    if (!ref)
        abort();
    refrc = u8norm_s(ref, refmax, src, nmode, &reflen);
    if (tight && refrc == EOK) {
        /* dmax around the exact size of the result with its NUL */
        const size_t need = reflen + 1, delta = fuzz_size(&in, 6);
        dsz = need + delta >= 3 ? need + delta - 3 : 0;
        dmax = dsz;
    } else {
        dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    }
    buf = (char8_t *)fuzz_str(&in, dsz, 0);
    orig = (char8_t *)fuzz_dup(buf, dsz);
    switch (mode) {
    case 0:
        rc = u8norm_s(U8B_NULL(char8_t *), dmax, src, nmode, lenp);
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!haslenp || len == 0);
        goto unchanged;
    case 1:
        rc = u8norm_s(buf, dmax, U8B_NULL(const char8_t *), nmode, lenp);
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!haslenp || len == 0);
        if (dmax && dmax <= RSIZE_MAX_STR) {
            FUZZ_ASSERT(buf[0] == '\0');
            FUZZ_ASSERT_UNCHANGED(orig, buf, 1, dsz);
            goto end;
        }
        goto unchanged;
    case 2: /* dest is src */
        if (dmax >= 5 && dmax <= ssz) {
            char8_t *sorig = (char8_t *)fuzz_dup(src, ssz);
            rc = u8norm_s(src, dmax, src, nmode, lenp);
            FUZZ_ASSERT(rc == ESOVRLP);
            FUZZ_ASSERT(!haslenp || len == 0);
            FUZZ_ASSERT(!memcmp(src, sorig, ssz));
            free(sorig);
            goto unchanged;
        }
        break;
    default:
        break;
    }

    rc = u8norm_s(buf, dmax, src, nmode, lenp);

    if (dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (dmax ? ESLEMAX : ESZEROL));
        FUZZ_ASSERT(!haslenp || len == 0);
        goto unchanged;
    }
    FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
    if (dmax < 5) {
        FUZZ_ASSERT(rc == ESLEMIN);
        FUZZ_ASSERT(buf[0] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, buf, 1, dsz);
        goto end;
    }
#ifndef HAVE_NORM_COMPAT
    if (compat) {
        FUZZ_ASSERT(rc == EOF);
        FUZZ_ASSERT(buf[0] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, buf, 1, dsz);
        goto end;
    }
#else
    (void)compat;
#endif
    if (k < 0) {
        /* unless dmax is exhausted before */
        FUZZ_ASSERT(rc == EILSEQ || rc == ESNOSPC);
        FUZZ_ASSERT(refrc == EILSEQ);
    } else {
        /* canonical decompositions at most triple the UTF-8 length */
        FUZZ_ASSERT(refrc == EOK);
        if (dmax >= refmax)
            FUZZ_ASSERT(rc == EOK);
        /* the result does not fit */
        if (dmax < reflen + 1)
            FUZZ_ASSERT(rc == ESNOSPC);
    }
    if (rc != EOK) {
        FUZZ_ASSERT(rc == EILSEQ || rc == ESNOSPC);
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_ASSERT(u8b_zero(buf, 0, dmax));
#else
        FUZZ_ASSERT(buf[0] == '\0');
#endif
        goto end;
    }
    {
        const size_t rlen = strnlen((const char *)buf, dmax);
        const rsize_t dmax2 = 3 * rlen + 10;
        char8_t *again = (char8_t *)malloc(dmax2);
        rsize_t len2;
        FUZZ_ASSERT(rlen < dmax);
        FUZZ_ASSERT(!haslenp || len == rlen);
        FUZZ_ASSERT(rlen == reflen && !memcmp(buf, ref, rlen + 1));
        FUZZ_ASSERT(u8_count(buf, rlen) >= 0);
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_ASSERT(u8b_zero(buf, rlen, dmax));
#endif
        if (!again)
            abort();
        /* normalizing again does not change NFD and NFC */
        if (nmode == WCSNORM_NFD || nmode == WCSNORM_NFC) {
            rc = u8norm_s(again, dmax2, buf, nmode, &len2);
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(len2 == rlen && !memcmp(again, buf, rlen + 1));
        }
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
        /* the same as the wide character normalization */
        {
            const size_t wmax = 3 * (size_t)k + 10;
            wchar_t *ws = (wchar_t *)malloc(((size_t)k + 1) * sizeof(wchar_t));
            wchar_t *wd = (wchar_t *)malloc(wmax * sizeof(wchar_t));
            size_t n;
            if (!ws || !wd)
                abort();
            rc = u8towcs_s(&n, ws, (rsize_t)k + 1, src, (rsize_t)k);
            FUZZ_ASSERT(rc == EOK && n == (size_t)k);
            rc = wcsnorm_s(wd, wmax, ws, nmode, &len2);
            FUZZ_ASSERT(rc == EOK);
            rc = wcstou8_s(&n, again, dmax2, wd, dmax2 - 1);
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(n == rlen && !memcmp(again, buf, rlen + 1));
            free(wd);
            free(ws);
        }
#endif
        free(again);
    }
    goto end;

unchanged:
    FUZZ_ASSERT(!memcmp(buf, orig, dsz));
end:
    free(orig);
    free(buf);
    free(ref);
    free(src);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
