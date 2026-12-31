/* qsort_s: 3 one-byte elements (a nondet nmemb times out), ascending or
   descending through the context; the result is sorted and a permutation of the
   input, the comparator only gets elements of the array. */
#include "verify.h"
#include "misc/qsort_s.c"

typedef struct {
    const unsigned char *base;
    size_t nmemb;
    int desc;
} ctx_t;

static int cmp(const void *a, const void *b, void *context) {
    const ctx_t *c = (const ctx_t *)context;
    const unsigned char *x = (const unsigned char *)a;
    const unsigned char *y = (const unsigned char *)b;
    assert(x >= c->base && x < c->base + c->nmemb);
    assert(y >= c->base && y < c->base + c->nmemb);
    return c->desc ? *y - *x : *x - *y;
}

int main(void) {
    unsigned char arr[3];
    unsigned char orig[3];
    rsize_t nmemb = 3;
    ctx_t ctx;
    size_t i, j, n1, n2;
    errno_t rc;

    NONDET_ARRAY(arr, {3, 1, 2});
    ASSUME(nmemb <= sizeof(arr));
    memcpy(orig, arr, sizeof(arr));
    ctx.base = arr;
    ctx.nmemb = nmemb;
    ctx.desc = NONDET_BOOL(0);

    rc = qsort_s(arr, nmemb, 1, cmp, &ctx);

    assert(rc == EOK);
    for (i = 1; i < nmemb; i++)
        assert(ctx.desc ? arr[i - 1] >= arr[i] : arr[i - 1] <= arr[i]);
    /* a permutation: each value occurs as often as before */
    for (i = 0; i < nmemb; i++) {
        for (n1 = n2 = j = 0; j < nmemb; j++) {
            n1 += orig[j] == orig[i];
            n2 += arr[j] == orig[i];
        }
        assert(n1 == n2);
    }
    for (i = nmemb; i < sizeof(arr); i++)
        assert(arr[i] == orig[i]);
    return 0;
}
