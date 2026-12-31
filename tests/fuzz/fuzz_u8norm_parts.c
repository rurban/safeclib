/* libFuzzer harness for the u8norm_s passes u8norm_reorder_s and
   u8norm_compose_s, see fuzz.h. src is an unterminated buffer of exactly len
   bytes, which may end in a truncated sequence, dest is mostly around the
   size of the result. Checks EILSEQ for an illegal src, ESNOSPC exactly when
   the result does not fit, the clearing, nothing written past dmax, and the
   result against wcsnorm_reorder_s/wcsnorm_compose_s.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    const size_t len = fuzz_size(&in, 24);
    const int compose = fuzz_bool(&in);
    const bool contig = fuzz_bool(&in);
    /* embedded NULs are code points 0 within len */
    const int nuls = fuzz_op(&in, 4) == 0;
    const size_t delta = fuzz_size(&in, 6);
    /* mostly around the size of the reordered src with its NUL */
    size_t dsz = fuzz_op(&in, 4) ? (len + 1 + delta >= 4 ? len + delta - 3 : 0)
                                 : fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_op(&in, 8) ? dsz : fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    char8_t *src = u8b_str(&in, len, 0);
    char8_t *buf = (char8_t *)fuzz_str(&in, dsz, 0);
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    wchar_t *ws = (wchar_t *)malloc((len + 1) * sizeof(wchar_t));
    size_t i, k = 0;
    int invalid = 0;
    rsize_t rlen = len;
    errno_t rc;

    fuzz_init();
    if (!ws)
        abort();
    for (i = 0; i < len; i++)
        if (!src[i] && !nuls)
            src[i] = 'n';
    for (i = 0; i < len;) {
        uint32_t cp;
        const int l = u8b_dec(src + i, len - i, &cp);
        if (!l) {
            invalid = 1;
            break;
        }
        ws[k++] = (wchar_t)cp;
        i += (size_t)l;
    }
    ws[k] = L'\0';

    if (compose)
        rc = u8norm_compose_s(buf, dmax, src, &rlen, contig);
    else
        rc = u8norm_reorder_s(buf, dmax, src, len);

    if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
        goto end;
    }
    FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
    if (invalid) {
        /* unless dmax is exhausted before */
        FUZZ_ASSERT(rc == EILSEQ || rc == ESNOSPC);
    } else if (!compose) {
        /* reordering keeps the length */
        FUZZ_ASSERT(rc == (dmax >= len + 1 ? EOK : ESNOSPC));
    } else if (dmax >= len + 1) {
        /* composing does not grow */
        FUZZ_ASSERT(rc == EOK);
    }
    if (rc != EOK) {
        FUZZ_ASSERT(rc == EILSEQ || rc == ESNOSPC);
        FUZZ_ASSERT(u8b_zero(buf, 0, dmax));
        goto end;
    }
    if (!compose)
        rlen = len;
    FUZZ_ASSERT(rlen < dmax && rlen <= len);
    FUZZ_ASSERT(buf[rlen] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
    FUZZ_ASSERT(u8b_zero(buf, rlen, dmax));
#endif
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    /* the same as the wide character passes, without NULs */
    if (!nuls) {
        wchar_t *wd = (wchar_t *)malloc((k + 2) * sizeof(wchar_t));
        char8_t *enc = (char8_t *)malloc(4 * k + 1);
        rsize_t wlen = k;
        size_t n;
        if (!wd || !enc)
            abort();
        if (compose)
            rc = wcsnorm_compose_s(wd, k + 2, ws, &wlen, contig);
        else
            rc = wcsnorm_reorder_s(wd, k + 2, ws, k);
        FUZZ_ASSERT(rc == EOK);
        rc = wcstou8_s(&n, enc, 4 * k + 1, wd, 4 * k);
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(n == rlen && !memcmp(enc, buf, rlen));
        free(enc);
        free(wd);
    }
#endif

end:
    free(ws);
    free(orig);
    free(buf);
    free(src);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
