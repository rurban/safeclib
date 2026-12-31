/* libFuzzer harness for strfirstdiff_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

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
    const char *d = dest;
    rsize_t idx = 99;
    rsize_t *resultp = &idx;
    errno_t rc;

    fuzz_init();
    if (mode == 3 && dsz && ssz) {
        /* a common prefix */
        size_t n = fuzz_index(&in, dsz < ssz ? dsz : ssz);
        memcpy(sbuf, dest, n);
    }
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

    rc = strfirstdiff_s(d, dmax, src, resultp);

    if (!resultp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!d || !src) {
        FUZZ_ASSERT(rc == ESNULLP && idx == 0);
    } else if (dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (dmax ? ESLEMAX : ESZEROL) && idx == 0);
    } else {
        /* the first differing index before a NUL in either, within dmax */
        size_t i = 0;
        while (i < dmax && d[i] && src[i] && d[i] == src[i])
            i++;
        if (i < dmax && d[i] && src[i]) {
            FUZZ_ASSERT(rc == EOK && idx == i);
        } else {
            FUZZ_ASSERT(rc == ESNODIFF && idx == 0);
        }
    }

    free(sbuf);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
