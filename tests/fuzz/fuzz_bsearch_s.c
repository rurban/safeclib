/* libFuzzer harness for bsearch_s, see fuzz.h. Searches a sorted array,
   compared to a linear search; the comparator gets the context, the key
   and only elements of the array.
   SPDX-License-Identifier: MIT */
#include "fuzz_strcore.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    size_t esz = fuzz_sort_size(&in);
    size_t n = fuzz_size(&in, esz > 16 ? 8 : FUZZ_MAX_SIZE);
    unsigned mode = fuzz_op(&in, 12);
    uint8_t *base = fuzz_mem(&in, n * esz);
    uint8_t *key = fuzz_mem(&in, esz);
    uint8_t *orig;
    const void *arr = base, *k = key;
    rsize_t nmemb = n, esize = esz;
    int (*cmp)(const void *, const void *, void *) = fuzz_sort_cmp;
    fuzz_sort_ctx ctx;
    errno_t expect = 0;
    const uint8_t *found;
    size_t i;
    int exists = 0;

    fuzz_init();
    fuzz_sort_init(&in, &ctx, base, n, esz);
    ctx.key = key;
    /* many equal keys */
    if (esz && fuzz_bool(&in)) {
        for (i = 0; i < n * esz; i++)
            base[i] &= 1;
        for (i = 0; i < esz; i++)
            key[i] &= 1;
    }
    fuzz_sort_ref(&ctx, base, 0);
    if (n && fuzz_bool(&in)) /* search an element */
        memcpy(key, base + fuzz_index(&in, n) * esz, esz);
    orig = fuzz_dup(base, n * esz);
    for (i = 0; i < n; i++)
        if (fuzz_sort_model(&ctx, key, base + i * esz) == 0)
            exists = 1;

    switch (mode) {
    case 0:
        arr = NULL;
        break;
    case 1:
        cmp = NULL;
        break;
    case 2:
        k = NULL;
        break;
    case 3:
        nmemb = RSIZE_MAX_MEM + 1 + fuzz_size(&in, 4);
        expect = ESLEMAX;
        break;
    case 4:
        esize = RSIZE_MAX_MEM + 1 + fuzz_size(&in, 4);
        expect = ESLEMAX;
        break;
    case 5: /* known base size: more elements must be rejected */
        nmemb = n + 1 + fuzz_size(&in, 4);
        if (esz)
            expect = ESNOSPC;
        break;
    default:
        break;
    }
    if (mode <= 2 && nmemb)
        expect = ESNULLP;

    errno = -1;
    if (mode == 5 || mode == 6)
        found = _bsearch_s_chk(k, arr, nmemb, esize, cmp, &ctx, n * esz);
    else
        found = bsearch_s(k, arr, nmemb, esize, cmp, &ctx);

    FUZZ_ASSERT(!memcmp(base, orig, n * esz));
    if (mode == 5 && !esz) /* empty elements all compare equal */
        exists = 1;
    if (expect || (mode <= 2 && !nmemb)) {
        FUZZ_ASSERT(found == NULL);
        FUZZ_ASSERT(errno == expect);
        FUZZ_ASSERT(ctx.calls == 0);
    } else {
        FUZZ_ASSERT(errno == 0);
        if (!exists) {
            FUZZ_ASSERT(found == NULL);
        } else {
            FUZZ_ASSERT(found != NULL);
            fuzz_sort_elem(&ctx, found);
            FUZZ_ASSERT(fuzz_sort_model(&ctx, key, found) == 0);
        }
    }

    free(orig);
    free(key);
    free(base);
    return 0;
}
