/* libFuzzer harness for wctou8_s, see fuzz.h. Checks the encoding against a
   model and libc wcrtomb() in C.UTF-8, the errors and the clearing.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if defined(SAFECLIB_ENABLE_U8) && !defined(SAFECLIB_DISABLE_WCHAR)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, 8);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    const unsigned mode = fuzz_op(&in, 16);
    /* mostly a valid code point, else a surrogate, beyond U+10FFFF or
       negative */
    const wchar_t wc = fuzz_bool(&in) ? (wchar_t)u8b_cp(&in) : fuzz_wchar(&in);
    char8_t *buf = (char8_t *)fuzz_str(&in, dsz, 0);
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    char8_t model[4];
    const int b = u8b_enc(model, (uint32_t)wc);
    int retval = 99;
    errno_t rc;

    fuzz_init();
    u8b_locale();
    /* libc agrees */
    {
        char mb[MB_LEN_MAX];
        mbstate_t st;
        size_t n;
        memset(&st, 0, sizeof(st));
        n = wcrtomb(mb, wc, &st);
        if (b)
            FUZZ_ASSERT(n == (size_t)b && !memcmp(mb, model, n));
        else if ((uint32_t)wc <= 0x10ffff) /* glibc encodes beyond */
            FUZZ_ASSERT(n == (size_t)-1);
    }

    switch (mode) {
    case 0:
        rc = wctou8_s(U8B_NULL(int *), buf, dmax, wc);
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
        goto end;
    case 1:
    case 2:
        rc = wctou8_s(&retval, U8B_NULL(char8_t *), dmax, wc);
        FUZZ_ASSERT(rc == ESNULLP && retval == -1);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
        goto end;
    default:
        break;
    }

    rc = wctou8_s(&retval, buf, dmax, wc);
    if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    } else if (!b || (rsize_t)b >= dmax) {
        FUZZ_ASSERT(rc == (b ? ESNOSPC : EILSEQ));
        FUZZ_ASSERT(retval == -1);
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_ASSERT(u8b_zero(buf, 0, dmax));
#else
        FUZZ_ASSERT(buf[0] == '\0');
#endif
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
    } else {
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(retval == b);
        FUZZ_ASSERT(!memcmp(buf, model, (size_t)b));
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_ASSERT(u8b_zero(buf, (size_t)b, dmax));
#else
        FUZZ_ASSERT(buf[b] == '\0');
#endif
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
    }

end:
    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
