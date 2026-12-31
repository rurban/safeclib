/* getenv_s: dest NULL with dmax 0 or dmax <= sizeof dest, len NULL or
   not: the value copied with *len, -1 when unset, ESNOSPC, ESNULLP for
   dest NULL with dmax > 0, with the clearing, nothing written past
   dmax. */
/* secure_getenv, before verify.h includes the libc headers */
#define _GNU_SOURCE
#include "verify.h"
#ifdef VERIFY_NONDET
/* esbmc models getenv, but not secure_getenv */
#define secure_getenv getenv
#endif
#include "os/getenv_s.c"
#include <stdlib.h>

int main(void) {
    char dest[5];
    rsize_t dmax = NONDET_UINT(4);
    int nodest = NONDET_BOOL(0);
    int nolen = NONDET_BOOL(0);
    size_t len = 99, *lenp = nolen ? NULL : &len;
    char *d = nodest ? NULL : dest;
    size_t i;
    errno_t rc;

#ifndef VERIFY_NONDET
    setenv("SAFEC_VERIFY", "abc", 1);
#endif
    for (i = 0; i < sizeof(dest); i++)
        dest[i] = 'x';
    ASSUME(dmax <= sizeof(dest));

    rc = getenv_s(lenp, d, dmax, "SAFEC_VERIFY");

    if (!d && dmax) {
        assert(rc == ESNULLP);
        assert(nolen || len == 0);
    } else if (rc == EOK) {
        if (d && dmax) {
            for (i = 0; i < dmax && dest[i]; i++)
                ;
            assert(i < dmax);
            assert(nolen || len == i);
#ifdef SAFECLIB_STR_NULL_SLACK
            for (; i < dmax; i++)
                assert(dest[i] == '\0');
#endif
        }
#ifndef VERIFY_NONDET
        assert(nolen || len == 3);
#endif
    } else {
        assert(rc == -1 || rc == ESNOSPC);
        assert(nolen || len == 0);
        for (i = 0; d && i < dmax; i++)
            assert(dest[i] == '\0');
#ifndef VERIFY_NONDET
        assert(rc == ESNOSPC && dmax && dmax <= 3);
#endif
    }
    for (i = d ? dmax : 0; i < sizeof(dest); i++)
        assert(dest[i] == 'x');
    return 0;
}
