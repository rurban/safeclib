/* libFuzzer harness for wcstou8_s, see fuzz.h. Checks the encoding against
   a model and libc wcstombs() in C.UTF-8, the errors, the clearing, that
   at most len bytes are written, and the round trip back with u8towcs_s.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if defined(SAFECLIB_ENABLE_U8) && !defined(SAFECLIB_DISABLE_WCHAR)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = 1 + fuzz_size(&in, FUZZ_MAX_SIZE / 4);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    /* mostly len >= dmax, else smaller */
    rsize_t len =
        fuzz_op(&in, 4) ? dsz + fuzz_size(&in, 4) : fuzz_index(&in, dsz + 1);
    const unsigned mode = fuzz_op(&in, 16);
    wchar_t *src = fuzz_wcs(&in, ssz, 1);
    char8_t *buf = (char8_t *)fuzz_str(&in, dsz, 0);
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    char8_t *model = (char8_t *)malloc(4 * ssz);
    char8_t *dest = buf;
    size_t retval = 99, i, written = 0;
    rsize_t room = dmax;
    errno_t rc, expect = EOK;

    fuzz_init();
    u8b_locale();
    if (!model)
        abort();
    /* the model: the first stop at the NUL, len, an illegal code point or
       the room for the final NUL, in this order at each code point */
    for (i = 0; written < len && src[i]; i++) {
        const int b = u8b_cplen((uint32_t)src[i]);
        if (!b) {
            expect = EILSEQ;
            break;
        }
        if (written + (size_t)b > len)
            break;
        if ((rsize_t)b >= room) {
            expect = ESNOSPC;
            break;
        }
        u8b_enc(model + written, (uint32_t)src[i]);
        written += (size_t)b;
        room -= (rsize_t)b;
    }
    /* libc agrees on a valid src */
    {
        size_t j, n = 0;
        int valid = 1;
        for (j = 0; src[j]; j++) {
            const int b = u8b_cplen((uint32_t)src[j]);
            if (!b)
                valid = 0;
            n += (size_t)b;
        }
        if (valid) {
            char *m = (char *)malloc(n + 1);
            if (!m)
                abort();
            FUZZ_ASSERT(wcstombs(m, src, n + 1) == n);
            if (expect == EOK && !src[i])
                FUZZ_ASSERT(n == written && !memcmp(m, model, n));
            free(m);
        }
    }

    switch (mode) {
    case 0:
        rc = wcstou8_s(U8B_NULL(size_t *), dest, dmax, src, len);
        FUZZ_ASSERT(rc == ESNULLP);
        goto unchanged;
    case 1:
        rc = wcstou8_s(&retval, U8B_NULL(char8_t *), dmax, src, len);
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(retval == 0);
        goto unchanged;
    case 2:
        rc = wcstou8_s(&retval, dest, dmax, U8B_NULL(const wchar_t *), len);
        if (dmax && dmax <= RSIZE_MAX_STR) {
            FUZZ_ASSERT(rc == ESNULLP);
            FUZZ_ASSERT(u8b_zero(buf, 0, dmax));
            FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
            goto end;
        }
        break;
    case 3: /* dest is src */
        if (dmax && dmax <= ssz * sizeof(wchar_t)) {
            wchar_t *sorig = (wchar_t *)fuzz_dup(src, ssz * sizeof(wchar_t));
            rc = wcstou8_s(&retval, (char8_t *)(void *)src, dmax, src, len);
            FUZZ_ASSERT(rc == ESOVRLP);
            FUZZ_ASSERT(retval == 0);
            FUZZ_ASSERT(u8b_zero(src, 0, dmax));
            FUZZ_ASSERT_UNCHANGED(sorig, src, dmax, ssz * sizeof(wchar_t));
            free(sorig);
            goto unchanged;
        }
        rc = wcstou8_s(&retval, dest, dmax, src, len);
        break;
    default:
        rc = wcstou8_s(&retval, dest, dmax, src, len);
        break;
    }

    if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(retval == 0);
        goto unchanged;
    }
    if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(retval == 0);
        goto unchanged;
    }
    FUZZ_ASSERT(rc == expect);
    if (rc == EOK) {
        FUZZ_ASSERT(retval == written);
        FUZZ_ASSERT(written <= len);
        FUZZ_ASSERT(!memcmp(buf, model, written));
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_ASSERT(u8b_zero(buf, written, dmax));
#else
        FUZZ_ASSERT(buf[written] == '\0');
#endif
        /* round trip back to the same wide characters */
        {
            wchar_t *back = (wchar_t *)malloc((i + 1) * sizeof(wchar_t));
            size_t n = 99;
            if (!back)
                abort();
            rc = u8towcs_s(&n, back, i + 1, buf, i);
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(n == i);
            FUZZ_ASSERT(!memcmp(back, src, i * sizeof(wchar_t)));
            free(back);
        }
    } else {
        FUZZ_ASSERT(retval == 0);
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_ASSERT(u8b_zero(buf, 0, dmax));
#else
        FUZZ_ASSERT(buf[0] == '\0');
#endif
    }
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
