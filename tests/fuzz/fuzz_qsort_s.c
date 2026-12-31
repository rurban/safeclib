/* libFuzzer harness for qsort_s, see fuzz.h. The result must be sorted by
   the comparator and a permutation of the input; the comparator gets the
   context and only elements of the array.
   SPDX-License-Identifier: MIT */
#include "fuzz_strcore.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    size_t esz = fuzz_sort_size(&in);
    size_t n = fuzz_size(&in, esz > 16 ? 8 : FUZZ_MAX_SIZE);
    unsigned mode = fuzz_op(&in, 12);
    uint8_t *base = fuzz_mem(&in, n * esz);
    uint8_t *orig = fuzz_dup(base, n * esz);
    uint8_t *arr = base;
    rsize_t nmemb = n, esize = esz;
    int (*cmp)(const void *, const void *, void *) = fuzz_sort_cmp;
    fuzz_sort_ctx ctx;
    errno_t rc, expect = EOK;
    size_t i;

    fuzz_init();
    fuzz_sort_init(&in, &ctx, base, n, esz);
    /* many equal keys */
    if (esz && fuzz_bool(&in))
        for (i = 0; i < n * esz; i++)
            base[i] &= 1;
    memcpy(orig, base, n * esz);

    switch (mode) {
    case 0:
        arr = NULL;
        if (nmemb)
            expect = ESNULLP;
        break;
    case 1:
        cmp = NULL;
        if (nmemb)
            expect = ESNULLP;
        break;
    case 2:
        nmemb = RSIZE_MAX_MEM + 1 + fuzz_size(&in, 4);
        expect = ESLEMAX;
        break;
    case 3:
        esize = RSIZE_MAX_MEM + 1 + fuzz_size(&in, 4);
        expect = ESLEMAX;
        break;
    case 4: /* known base size: more elements must be rejected */
        nmemb = n + 1 + fuzz_size(&in, 4);
        if (esz)
            expect = ESNOSPC;
        break;
    default:
        break;
    }

    if (mode == 4 || mode == 5)
        rc = _qsort_s_chk(arr, nmemb, esize, cmp, &ctx, n * esz);
    else
        rc = qsort_s(arr, nmemb, esize, cmp, &ctx);

    FUZZ_ASSERT(rc == expect);
    if (mode <= 4) {
        FUZZ_ASSERT(ctx.calls == 0);
        FUZZ_ASSERT(!memcmp(base, orig, n * esz));
    } else {
        if (n > 1 && esz)
            FUZZ_ASSERT(ctx.calls > 0);
        for (i = 1; i < n; i++)
            FUZZ_ASSERT(fuzz_sort_model(&ctx, base + (i - 1) * esz,
                                        base + i * esz) <= 0);
        /* a permutation */
        fuzz_sort_ref(&ctx, base, 1);
        fuzz_sort_ref(&ctx, orig, 1);
        FUZZ_ASSERT(!memcmp(base, orig, n * esz));
    }

    free(orig);
    free(base);
    return 0;
}
