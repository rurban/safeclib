/* libFuzzer harness for towfc_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"
#include <ctype.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, 8);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    int null_dest = fuzz_op(&in, 16) == 0;
    const uint32_t src = (uint32_t)fuzz_wchar(&in);
    wchar_t *dest = fuzz_wcs(&in, dsz, 0);
    wchar_t *orig = fuzz_dup(dest, FUZZ_WSZ(dsz));
    int rc, i;

    fuzz_init();

    rc = towfc_s(null_dest ? NULL : dest, dmax, src);

    if (null_dest) {
        FUZZ_ASSERT(rc == -ESNULLP);
        FUZZ_ASSERT(!memcmp(dest, orig, FUZZ_WSZ(dsz)));
    } else if (dmax < 4) {
        FUZZ_ASSERT(rc == -ESLEMIN);
        FUZZ_ASSERT(!memcmp(dest, orig, FUZZ_WSZ(dsz)));
    } else if (dmax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == -ESLEMAX);
        FUZZ_ASSERT(!memcmp(dest, orig, FUZZ_WSZ(dsz)));
    } else {
        const int n = iswfc(src);
        FUZZ_ASSERT(rc == -ESNOTFND || (rc >= 1 && rc <= 3));
        /* the multi-char foldings */
        if (n > 1)
            FUZZ_ASSERT(rc == n);
        if (src < 128) {
            FUZZ_ASSERT(dest[0] == tolower((int)src));
            FUZZ_ASSERT(rc == (isupper((int)src) ? 1 : -ESNOTFND));
        }
        if (src > 0x10ffff || (src >= 0xd800 && src < 0xe000))
            FUZZ_ASSERT(rc == -ESNOTFND);
        if (rc < 0) {
            /* no folding: the char itself */
            FUZZ_ASSERT((uint32_t)dest[0] == src);
            FUZZ_ASSERT(dest[1] == L'\0');
        } else {
            FUZZ_ASSERT(dest[rc] == L'\0');
            for (i = 0; i < rc; i++) {
                wchar_t tmp[4];
                FUZZ_ASSERT(dest[i] != L'\0');
                /* case folding is idempotent */
                FUZZ_ASSERT(towfc_s(tmp, 4, (uint32_t)dest[i]) == -ESNOTFND);
                FUZZ_ASSERT(tmp[0] == dest[i]);
            }
            if (rc == 1)
                FUZZ_ASSERT((uint32_t)dest[0] != src);
        }
        /* writes max 3 chars and the NUL */
        FUZZ_ASSERT_UNCHANGED(orig, dest, FUZZ_WSZ(4), FUZZ_WSZ(dsz));
    }

    free(orig);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
