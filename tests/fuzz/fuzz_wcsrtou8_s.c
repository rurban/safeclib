/* libFuzzer harness for wcsrtou8_s, see fuzz.h. Converts the src in chunks
   of at most len bytes into a small dest, restarting at *srcp, and checks
   each chunk, the errors and the clearing against a model, which is checked
   against libc wcstombs() in C.UTF-8.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if defined(SAFECLIB_ENABLE_U8) && !defined(SAFECLIB_DISABLE_WCHAR)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, 12);
    size_t ssz = 1 + fuzz_size(&in, FUZZ_MAX_SIZE / 4);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    rsize_t len = fuzz_size(&in, 14);
    const unsigned mode = fuzz_op(&in, 16);
    wchar_t *src = fuzz_wcs(&in, ssz, 1);
    char8_t *buf = (char8_t *)fuzz_str(&in, dsz, 0);
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    char8_t *model = (char8_t *)malloc(4 * ssz);
    char8_t *dest = buf;
    const wchar_t *p = src;
    mbstate_t ps;
    size_t retval = 99, i, calls, k = 0, out = 0;
    int invalid = 0;
    errno_t rc;

    fuzz_init();
    u8b_locale();
    memset(&ps, 0, sizeof(ps));
    if (!model)
        abort();
    /* the model: k valid code points, then the NUL or an illegal one */
    for (i = 0; src[i]; i++) {
        const int b = u8b_cplen((uint32_t)src[i]);
        if (!b) {
            invalid = 1;
            break;
        }
        u8b_enc(model + out, (uint32_t)src[i]);
        out += (size_t)b;
    }
    k = i;
    /* glibc still encodes code points beyond U+10FFFF */
    if (!invalid)
        FUZZ_ASSERT(wcstombs(NULL, src, 0) == out);

    switch (mode) {
    case 0:
        rc = wcsrtou8_s(U8B_NULL(size_t *), dest, dmax, &p, len, &ps);
        FUZZ_ASSERT(rc == ESNULLP);
        goto unchanged;
    case 1:
        rc = wcsrtou8_s(&retval, dest, dmax, &p, len, U8B_NULL(mbstate_t *));
        FUZZ_ASSERT(rc == ESNULLP && retval == 0);
        goto unchanged;
    case 2:
        rc = wcsrtou8_s(&retval, dest, dmax, U8B_NULL(const wchar_t **), len,
                        &ps);
        FUZZ_ASSERT(rc == ESNULLP && retval == 0);
        goto unchanged;
    case 3:
        p = NULL;
        rc = wcsrtou8_s(&retval, dest, dmax, &p, len, &ps);
        FUZZ_ASSERT(rc == ESNULLP && retval == 0);
        goto unchanged;
    case 4: /* dest is src */
        if (dmax && dmax <= ssz * sizeof(wchar_t)) {
            wchar_t *sorig = (wchar_t *)fuzz_dup(src, ssz * sizeof(wchar_t));
            rc =
                wcsrtou8_s(&retval, (char8_t *)(void *)src, dmax, &p, len, &ps);
            FUZZ_ASSERT(rc == ESOVRLP && retval == 0 && p == src);
            FUZZ_ASSERT(u8b_zero(src, 0, dmax));
            FUZZ_ASSERT_UNCHANGED(sorig, src, dmax, ssz * sizeof(wchar_t));
            free(sorig);
            goto unchanged;
        }
        break;
    case 5: /* count only */
        dest = NULL;
        break;
    default:
        break;
    }

    if (dest && dmax == 0) {
        rc = wcsrtou8_s(&retval, dest, dmax, &p, len, &ps);
        FUZZ_ASSERT(rc == ESZEROL && retval == 0 && p == src);
        goto unchanged;
    }
    if (dest && dmax > RSIZE_MAX_STR) {
        rc = wcsrtou8_s(&retval, dest, dmax, &p, len, &ps);
        FUZZ_ASSERT(rc == ESLEMAX && retval == 0 && p == src);
        goto unchanged;
    }

    /* restart until the NUL or the illegal code point is reached, or no
       progress is possible */
    out = 0;
    i = 0;
    for (calls = 0; calls <= k + 1; calls++) {
        /* at most len bytes, and with dest at most dmax - 1 */
        size_t n = 0, j = i;
        int err = 0;
        while (n < len && src[j]) {
            const int b = u8b_cplen((uint32_t)src[j]);
            if (!b) {
                err = 1;
                break;
            }
            if (n + (size_t)b > len || (dest && (rsize_t)b >= dmax - n))
                break;
            n += (size_t)b;
            j++;
        }
        rc = wcsrtou8_s(&retval, dest, dmax, &p, len, &ps);
        if (err) {
            FUZZ_ASSERT(rc == EILSEQ);
            FUZZ_ASSERT(retval == 0);
            FUZZ_ASSERT(p == src + k);
            if (dest) {
#ifdef SAFECLIB_STR_NULL_SLACK
                FUZZ_ASSERT(u8b_zero(buf, 0, dmax));
#else
                FUZZ_ASSERT(buf[0] == '\0');
#endif
            }
            break;
        }
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(retval == n);
        FUZZ_ASSERT(p == src + j);
        if (dest) {
            FUZZ_ASSERT(!memcmp(buf, model + out, n));
#ifdef SAFECLIB_STR_NULL_SLACK
            FUZZ_ASSERT(u8b_zero(buf, n, dmax));
#else
            FUZZ_ASSERT(buf[n] == '\0');
#endif
        }
        out += n;
        i = j;
        if (!n)
            break;
    }
    FUZZ_ASSERT(calls <= k + 1);
    if (dest)
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
    goto end;

unchanged:
    FUZZ_ASSERT(!memcmp(buf, orig, dsz));
end:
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
