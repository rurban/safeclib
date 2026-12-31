/* bsearch_s: a sorted array of up to 4 ints, any key; found iff an
   element equals the key, the comparator gets the context, the key and
   only elements of the array. */
#include "verify.h"
#include "misc/bsearch_s.c"

typedef struct {
    const int *base, *key;
    size_t nmemb;
} ctx_t;

static int cmp(const void *k, const void *e, void *context) {
    const ctx_t *c = (const ctx_t *)context;
    const int *x = (const int *)k, *y = (const int *)e;
    assert(x == c->key);
    assert(y >= c->base && y < c->base + c->nmemb);
    return *x < *y ? -1 : *x > *y;
}

int main(void) {
    int arr[4];
    int key = NONDET_INT(2);
    rsize_t nmemb = NONDET_UINT(4);
    ctx_t ctx;
    const int *found;
    size_t i;
    int exists = 0;

    NONDET_ARRAY(arr, {1, 2, 2, 5});
    ASSUME(nmemb <= 4);
    for (i = 1; i < nmemb; i++)
        ASSUME(arr[i - 1] <= arr[i]);
    for (i = 0; i < nmemb; i++)
        exists |= arr[i] == key;
    ctx.base = arr;
    ctx.key = &key;
    ctx.nmemb = nmemb;

    found = (const int *)bsearch_s(&key, arr, nmemb, sizeof(int), cmp, &ctx);

    if (exists) {
        assert(found >= arr && found < arr + nmemb);
        assert(*found == key);
    } else {
        assert(found == NULL);
    }
    return 0;
}
