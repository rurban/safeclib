/* qsort_s: the constraint violations NULL base or compar with nmemb > 0,
   nmemb or size beyond RSIZE_MAX_MEM, and the no-ops nmemb 0 or 1, all
   without touching the array or calling compar. Each case has its own
   call with constant sizes: a nondet nmemb times out. */
#include "verify.h"
#include "misc/qsort_s.c"

static int cmp(const void *a, const void *b, void *context) {
    (void)a;
    (void)b;
    (void)context;
    assert(0);
    return 0;
}

int main(void) {
    unsigned char arr[2];
    unsigned char orig[2];
    unsigned char *base = arr, *nobase = NULL;
    int (*nocmp)(const void *, const void *, void *) = NULL;
    int which = NONDET_INT(0);
    errno_t rc;

    NONDET_ARRAY(arr, {2, 1});
    ASSUME(which >= 0 && which <= 5);
    memcpy(orig, arr, sizeof(arr));

    switch (which) {
    case 0:
        rc = qsort_s(nobase, 2, 1, cmp, NULL);
        assert(rc == ESNULLP);
        break;
    case 1:
        rc = qsort_s(base, 2, 1, nocmp, NULL);
        assert(rc == ESNULLP);
        break;
    case 2:
        rc = qsort_s(base, RSIZE_MAX_MEM + 1, 1, cmp, NULL);
        assert(rc == ESLEMAX);
        break;
    case 3:
        rc = qsort_s(base, 2, RSIZE_MAX_MEM + 1, cmp, NULL);
        assert(rc == ESLEMAX);
        break;
    case 4:
        rc = qsort_s(nobase, 0, 1, nocmp, NULL);
        assert(rc == EOK);
        break;
    default:
        rc = qsort_s(base, 1, 1, cmp, NULL);
        assert(rc == EOK);
        break;
    }
    assert(arr[0] == orig[0] && arr[1] == orig[1]);
    return 0;
}
