/* libFuzzer harness for u8towcs_s, see fuzz.h. Checks the decoding against
   a strict RFC 3629 model and libc mbstowcs() in C.UTF-8, the errors, the
   clearing, and the round trip back with wcstou8_s.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if defined(SAFECLIB_ENABLE_U8) && !defined(SAFECLIB_DISABLE_WCHAR)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE / 2);
    size_t ssz = 1 + fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    /* mostly len >= dmax, else smaller or too large */
    const unsigned lmode = fuzz_op(&in, 8);
    rsize_t len = lmode == 0  ? RSIZE_MAX_WSTR + 1
                  : lmode < 3 ? fuzz_index(&in, dsz + 1)
                              : dsz + fuzz_size(&in, 4);
    const unsigned mode = fuzz_op(&in, 16);
    char8_t *src = u8b_str(&in, ssz, 1);
    wchar_t *buf = (wchar_t *)fuzz_mem(&in, dsz * sizeof(wchar_t));
    wchar_t *orig = (wchar_t *)fuzz_dup(buf, dsz * sizeof(wchar_t));
    wchar_t *model = (wchar_t *)malloc(ssz * sizeof(wchar_t));
    wchar_t *dest = buf;
    size_t retval = 99, k = 0, i;
    int invalid = 0;
    errno_t rc;

    fuzz_init();
    u8b_locale();
    if (!model)
        abort();
    /* the model: k code points, then the NUL or an illegal sequence */
    for (i = 0; src[i];) {
        uint32_t cp;
        const int l = u8b_dec(src + i, ssz - i, &cp);
        if (!l) {
            invalid = 1;
            break;
        }
        model[k++] = (wchar_t)cp;
        i += (size_t)l;
    }
    /* libc agrees on a valid src. glibc still decodes beyond U+10FFFF */
    if (!invalid) {
        FUZZ_ASSERT(mbstowcs(NULL, (const char *)src, 0) == k);
        {
            wchar_t *w = (wchar_t *)malloc((k + 1) * sizeof(wchar_t));
            if (!w)
                abort();
            FUZZ_ASSERT(mbstowcs(w, (const char *)src, k + 1) == k);
            FUZZ_ASSERT(!memcmp(w, model, k * sizeof(wchar_t)));
            free(w);
        }
    }

    switch (mode) {
    case 0:
        rc = u8towcs_s(U8B_NULL(size_t *), dest, dmax, src, len);
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz * sizeof(wchar_t)));
        goto done;
    case 1:
        /* a too large dmax would be only terminated, not in the contract */
        if (dmax > RSIZE_MAX_WSTR)
            dmax = dsz;
        rc = u8towcs_s(&retval, dest, dmax, U8B_NULL(const char8_t *), len);
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(retval == 0);
        FUZZ_ASSERT(u8b_zero(buf, 0, dmax * sizeof(wchar_t)));
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax * sizeof(wchar_t),
                              dsz * sizeof(wchar_t));
        goto done;
    case 2: /* count only */
        dest = NULL;
        break;
    case 3: /* dest is src */
        if (dmax && dmax <= RSIZE_MAX_WSTR && len <= RSIZE_MAX_WSTR &&
            dmax <= ssz / sizeof(wchar_t)) {
            char8_t *sorig = (char8_t *)fuzz_dup(src, ssz);
            rc = u8towcs_s(&retval, (wchar_t *)(void *)src, dmax, src, len);
            FUZZ_ASSERT(rc == ESOVRLP);
            FUZZ_ASSERT(retval == 0);
            FUZZ_ASSERT(u8b_zero(src, 0, dmax * sizeof(wchar_t)));
            FUZZ_ASSERT_UNCHANGED(sorig, src, dmax * sizeof(wchar_t), ssz);
            free(sorig);
            goto done;
        }
        break;
    default:
        break;
    }

    rc = u8towcs_s(&retval, dest, dmax, src, len);

    if (!dest) {
        FUZZ_ASSERT(rc == (invalid ? EILSEQ : EOK));
        FUZZ_ASSERT(retval == (invalid ? 0 : k));
        goto done;
    }
    if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(retval == 0);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz * sizeof(wchar_t)));
        goto done;
    }
    if (dmax > RSIZE_MAX_WSTR || len > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(retval == 0);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz * sizeof(wchar_t)));
        goto done;
    }
    {
        /* the first stop: the illegal sequence, len or the room for the
           final L'\0', in this order at each code point */
        errno_t expect = EOK;
        for (i = 0; i <= k; i++) {
            if (i == k) {
                if (invalid)
                    expect = EILSEQ;
                break;
            }
            if (i >= len || i + 1 >= dmax) {
                expect = ESNOSPC;
                break;
            }
        }
        FUZZ_ASSERT(rc == expect);
        if (rc == EOK) {
            FUZZ_ASSERT(retval == k);
            FUZZ_ASSERT(!memcmp(buf, model, k * sizeof(wchar_t)));
#ifdef SAFECLIB_STR_NULL_SLACK
            FUZZ_ASSERT(
                u8b_zero(buf, k * sizeof(wchar_t), dmax * sizeof(wchar_t)));
#else
            FUZZ_ASSERT(buf[k] == L'\0');
#endif
        } else {
            FUZZ_ASSERT(retval == 0);
#ifdef SAFECLIB_STR_NULL_SLACK
            FUZZ_ASSERT(u8b_zero(buf, 0, dmax * sizeof(wchar_t)));
#else
            FUZZ_ASSERT(buf[0] == L'\0');
#endif
        }
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax * sizeof(wchar_t),
                              dsz * sizeof(wchar_t));

        /* round trip back to the same UTF-8 */
        if (rc == EOK) {
            const size_t slen = strlen((const char *)src);
            char8_t *back = (char8_t *)malloc(slen + 1);
            size_t n = 99;
            if (!back)
                abort();
            rc = wcstou8_s(&n, back, slen + 1, buf, slen);
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(n == slen);
            FUZZ_ASSERT(!memcmp(back, src, slen + 1));
            free(back);
        }
    }

done:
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
