/* libFuzzer harness for strcoll_s, see fuzz.h. strcoll_s passes both
   strings to strcoll(), so dest must be terminated within dmax.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char *dest = fuzz_str(&in, dsz, 1);
    char *sbuf = fuzz_str(&in, ssz, 1);
    const char *d = dest;
    const char *src = ssz ? sbuf : "";
    int result = -1;
    int *resultp = &result;
    errno_t rc;

    fuzz_init();
    /* terminated within dmax */
    if (dmax && dmax <= dsz)
        dest[dmax - 1] = '\0';
    if (!dsz)
        d = "";
    if (mode == 0)
        d = NULL;
    else if (mode == 1)
        src = NULL;
    else if (mode == 2)
        resultp = NULL;

    rc = strcoll_s(d, dmax, src, resultp);

    if (!resultp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!d || !src) {
        FUZZ_ASSERT(rc == ESNULLP && result == 0);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL && result == 0);
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX && result == 0);
    } else {
        int std = strcoll(d, src);
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT((result > 0) == (std > 0) && (result < 0) == (std < 0));
        FUZZ_ASSERT(!result == !strcmp(d, src));
    }

    free(sbuf);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
