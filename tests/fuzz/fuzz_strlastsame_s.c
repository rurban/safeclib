/* libFuzzer harness for strlastsame_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = fuzz_str(&in, ssz, fuzz_bool(&in));
    char *orig = fuzz_dup(buf, dsz);
    char *sorig;
    const char *dest = buf;
    const char *src = ssz ? sbuf : "";
    rsize_t result = 42;
    rsize_t *resultp = &result;
    size_t i;
    errno_t rc;

    fuzz_init();
    /* src is a string: terminated, or at least dmax long */
    if (ssz && strnlen(sbuf, ssz) == ssz && ssz < dmax)
        sbuf[ssz - 1] = '\0';
    sorig = fuzz_dup(sbuf, ssz);
    if (mode == 0)
        dest = NULL;
    else if (mode == 1)
        src = NULL;
    else if (mode == 2)
        resultp = NULL;
    else if (mode == 3)
        src = dest; /* all same */

    rc = strlastsame_s(dest, dmax, src, resultp);

    if (!resultp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!dest || !src) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(result == 0);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(result == 0);
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(result == 0);
    } else {
        int found = 0;
        size_t model = 0;
        for (i = 0; i < dmax && dest[i] && src[i]; i++)
            if (dest[i] == src[i]) {
                found = 1;
                model = i;
            }
        FUZZ_ASSERT(rc == (found ? EOK : ESNOTFND));
        FUZZ_ASSERT(result == model);
    }
    FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
    FUZZ_ASSERT_UNCHANGED(sorig, sbuf, 0, ssz);

    free(sorig);
    free(orig);
    free(sbuf);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
