/* libFuzzer harness for u8lwr_s, see fuzz.h. Runs in the C.UTF-8 locale
   (if available), where towlower() maps non-ASCII codepoints too.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"
#include <locale.h>
#include <wctype.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    static int locale_done;
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    /* dest is read up to the NUL or dmax bytes: unterminated is fine */
    char8_t *buf = fuzz_u8text(&in, dsz, fuzz_bool(&in), fuzz_bool(&in));
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    char8_t *dest = mode == 0 ? NULL : buf;
    size_t off;
    errno_t rc;

    fuzz_init();
    if (!locale_done) {
        setlocale(LC_CTYPE, "C.UTF-8");
        locale_done = 1;
    }

    rc = u8lwr_s(dest, dmax);

    if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (!u8a_valid(orig, dmax)) {
        FUZZ_ASSERT(rc == EILSEQ);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else {
        /* model: towlower() of each codepoint up to the NUL or dmax */
        char8_t *lower = (char8_t *)malloc(dmax * 4 + 1);
        size_t i = 0, len = 0;
        if (!lower)
            abort();
        while (i < dmax && orig[i]) {
            int n = u8a_seqlen(orig + i, dmax - i);
            uint32_t cp = u8a_decode(orig + i, n);
            len +=
                (size_t)u8a_encode((uint32_t)towlower((wint_t)cp), lower + len);
            i += (size_t)n;
        }
        if (len + 1 > dmax) {
            FUZZ_ASSERT(rc == ESNOSPC);
            FUZZ_ASSERT(!memcmp(dest, orig, dsz));
        } else {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(!memcmp(dest, lower, len));
            for (off = len; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
            FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
            /* idempotent */
            memcpy(lower, dest, dmax);
            FUZZ_ASSERT(u8lwr_s(dest, dmax) == EOK);
            FUZZ_ASSERT(!memcmp(dest, lower, dmax));
        }
        free(lower);
    }

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
