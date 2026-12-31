/* libFuzzer harness for u8upr_s, see fuzz.h. Checks the result against
   towupper() of each decoded code point in C.UTF-8, the errors, and that
   nothing past dmax is touched.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"
#include <wctype.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if defined(SAFECLIB_ENABLE_U8) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    const int nulldest = fuzz_op(&in, 16) == 0;
    /* dest may be unterminated: it is not read past dmax */
    char8_t *buf = u8b_str(&in, dsz, fuzz_bool(&in));
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    char8_t *model = (char8_t *)malloc(4 * dsz + 1);
    size_t i = 0, used = 0;
    errno_t rc, expect = EOK;

    fuzz_init();
    u8b_locale();
    if (!model)
        abort();
    rc = u8upr_s(nulldest ? NULL : buf, dmax);

    if (nulldest) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
        goto end;
    }
    if (dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (dmax ? ESLEMAX : ESZEROL));
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
        goto end;
    }
    /* the model: up to the NUL or dmax bytes */
    while (i < dmax && orig[i]) {
        uint32_t cp;
        const int l = u8b_dec(orig + i, dmax - i, &cp);
        if (!l) {
            expect = EILSEQ;
            break;
        }
        used += (size_t)u8b_enc(model + used, (uint32_t)towupper((wint_t)cp));
        i += (size_t)l;
    }
    if (expect == EOK && used + 1 > dmax)
        expect = ESNOSPC;
    FUZZ_ASSERT(rc == expect);
    if (rc == EOK) {
        FUZZ_ASSERT(!memcmp(buf, model, used));
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_ASSERT(u8b_zero(buf, used, dmax));
#else
        FUZZ_ASSERT(buf[used] == '\0');
#endif
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
    } else {
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    }

end:
    free(model);
    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
