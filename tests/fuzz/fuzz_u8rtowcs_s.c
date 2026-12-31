/* libFuzzer harness for u8rtowcs_s, see fuzz.h. Converts the src in chunks
   of at most len wide characters into a small dest, restarting at *srcp,
   and checks each chunk, the errors and the clearing against a strict
   RFC 3629 model, which is checked against libc mbstowcs() in C.UTF-8.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if defined(SAFECLIB_ENABLE_U8) && !defined(SAFECLIB_DISABLE_WCHAR)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, 8);
    size_t ssz = 1 + fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    const unsigned lmode = fuzz_op(&in, 8);
    rsize_t len = lmode == 0 ? RSIZE_MAX_WSTR + 1 : fuzz_size(&in, 10);
    const unsigned mode = fuzz_op(&in, 16);
    char8_t *src = u8b_str(&in, ssz, 1);
    wchar_t *buf = (wchar_t *)fuzz_mem(&in, dsz * sizeof(wchar_t));
    wchar_t *orig = (wchar_t *)fuzz_dup(buf, dsz * sizeof(wchar_t));
    wchar_t *model = (wchar_t *)malloc(ssz * sizeof(wchar_t));
    size_t *offs = (size_t *)malloc((ssz + 1) * sizeof(size_t));
    wchar_t *dest = buf;
    const char8_t *p = src;
    mbstate_t ps;
    size_t retval = 99, k = 0, i, done = 0, calls;
    int invalid = 0;
    errno_t rc;

    fuzz_init();
    u8b_locale();
    memset(&ps, 0, sizeof(ps));
    if (!model || !offs)
        abort();
    /* the model: k code points starting at offs[], then the NUL or an
       illegal sequence at offs[k] */
    for (i = 0; src[i];) {
        uint32_t cp;
        const int l = u8b_dec(src + i, ssz - i, &cp);
        if (!l) {
            invalid = 1;
            break;
        }
        offs[k] = i;
        model[k++] = (wchar_t)cp;
        i += (size_t)l;
    }
    offs[k] = i;
    /* glibc still decodes beyond U+10FFFF */
    if (!invalid)
        FUZZ_ASSERT(mbstowcs(NULL, (const char *)src, 0) == k);

    switch (mode) {
    case 0:
        rc = u8rtowcs_s(U8B_NULL(size_t *), dest, dmax, &p, len, &ps);
        FUZZ_ASSERT(rc == ESNULLP);
        goto unchanged;
    case 1:
        rc = u8rtowcs_s(&retval, dest, dmax, &p, len, U8B_NULL(mbstate_t *));
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(retval == 0);
        goto unchanged;
    case 2:
        rc = u8rtowcs_s(&retval, dest, dmax, U8B_NULL(const char8_t **), len,
                        &ps);
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(retval == 0);
        goto unchanged;
    case 3:
        /* a too large dmax would be only terminated, not in the contract */
        if (dmax > RSIZE_MAX_WSTR)
            dmax = dsz;
        p = NULL;
        rc = u8rtowcs_s(&retval, dest, dmax, &p, len, &ps);
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(retval == 0);
        FUZZ_ASSERT(u8b_zero(buf, 0, dmax * sizeof(wchar_t)));
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax * sizeof(wchar_t),
                              dsz * sizeof(wchar_t));
        goto end;
    case 4: /* count only */
        dest = NULL;
        break;
    default:
        break;
    }

    if (dest && dmax == 0) {
        rc = u8rtowcs_s(&retval, dest, dmax, &p, len, &ps);
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(retval == 0 && p == src);
        goto unchanged;
    }
    if (dest && (dmax > RSIZE_MAX_WSTR || len > RSIZE_MAX_WSTR)) {
        rc = u8rtowcs_s(&retval, dest, dmax, &p, len, &ps);
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(retval == 0 && p == src);
        goto unchanged;
    }

    /* restart until the NUL or the illegal sequence is reached, or no
       progress is possible */
    for (calls = 0; calls <= k + 1; calls++) {
        /* at most len, and with dest at most dmax - 1 code points */
        size_t n = k - done;
        if (n > len)
            n = len;
        if (dest && n > dmax - 1)
            n = dmax - 1;
        rc = u8rtowcs_s(&retval, dest, dmax, &p, len, &ps);
        if (invalid && done + n == k && n < len) {
            /* the illegal sequence was reached, before checking the room */
            FUZZ_ASSERT(rc == EILSEQ);
            FUZZ_ASSERT(retval == 0);
            FUZZ_ASSERT(p == src + offs[k]);
            if (dest) {
#ifdef SAFECLIB_STR_NULL_SLACK
                FUZZ_ASSERT(u8b_zero(buf, 0, dmax * sizeof(wchar_t)));
#else
                FUZZ_ASSERT(buf[0] == L'\0');
#endif
            }
            break;
        }
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(retval == n);
        FUZZ_ASSERT(p == src + offs[done + n]);
        if (dest) {
            FUZZ_ASSERT(!memcmp(buf, model + done, n * sizeof(wchar_t)));
#ifdef SAFECLIB_STR_NULL_SLACK
            FUZZ_ASSERT(
                u8b_zero(buf, n * sizeof(wchar_t), dmax * sizeof(wchar_t)));
#else
            FUZZ_ASSERT(buf[n] == L'\0');
#endif
        }
        done += n;
        if (!n)
            break;
    }
    FUZZ_ASSERT(calls <= k + 1);
    if (dest)
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax * sizeof(wchar_t),
                              dsz * sizeof(wchar_t));
    goto end;

unchanged:
    FUZZ_ASSERT(!memcmp(buf, orig, dsz * sizeof(wchar_t)));
end:
    free(offs);
    free(model);
    free(orig);
    free(buf);
    free(src);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
