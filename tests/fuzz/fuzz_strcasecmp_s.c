/* libFuzzer harness for strcasecmp_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"
#include <ctype.h>
#include <strings.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char *dest = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = fuzz_str(&in, ssz, fuzz_bool(&in));
    const char *src = sbuf;
    int result = -1;
    int *resultp = &result;
    const char *d = dest;
    errno_t rc;

    fuzz_init();
    /* dest is read up to dmax, src is terminated or at least dmax long */
    if (ssz && strnlen(sbuf, ssz) == ssz && ssz < dmax)
        sbuf[ssz - 1] = '\0';
    if (!ssz)
        src = "";
    if (mode == 0)
        d = NULL;
    else if (mode == 1)
        src = NULL;
    else if (mode == 2)
        resultp = NULL;
    else if (mode == 3 && dmax <= ssz)
        src = d = sbuf; /* the same string */

    rc = strcasecmp_s(d, dmax, src, resultp);

    if (!resultp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!d || !src) {
        FUZZ_ASSERT(rc == ESNULLP && result == 0);
    } else if (dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (dmax ? ESLEMAX : ESZEROL) && result == 0);
    } else {
        const unsigned char *ud = (const unsigned char *)d;
        const unsigned char *us = (const unsigned char *)src;
        size_t i = 0;
        int expect = 0;
        /* compares the uppercased chars, up to dmax chars */
        while (i < dmax && ud[i] && us[i] && toupper(ud[i]) == toupper(us[i]))
            i++;
        if (i < dmax)
            expect = toupper(ud[i]) - toupper(us[i]);
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(result == expect);
        /* libc lowercases, so only the equality agrees */
        if (strnlen(d, dmax) < dmax && (!ssz || strnlen(src, ssz) < ssz))
            FUZZ_ASSERT(!result == !strcasecmp(d, src));
    }

    free(sbuf);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
