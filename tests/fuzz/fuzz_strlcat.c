/* libFuzzer harness for strlcat, see fuzz.h. safeclib only provides it when
   the libc lacks it (HAVE_STRLCAT undefined).
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef HAVE_STRLCAT
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t dsize = fuzz_index(&in, dsz + 1);
    unsigned mode = fuzz_op(&in, 8);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = fuzz_str(&in, ssz, 1);
    char *orig = fuzz_dup(buf, dsz);
    char *sorig = fuzz_dup(sbuf, ssz);
    char *dest = buf;
    const char *src = ssz ? sbuf : "";
    size_t ret, dlen;

    fuzz_init();
    if (mode == 0)
        dest = NULL;
    else if (mode == 1)
        src = NULL;
    else if (mode == 2)
        dsize = dsz;
    /* dest may be unterminated within dsize: then nothing is appended */
    dlen = dest ? strnlen(dest, dsize) : 0;

    ret = strlcat(dest, src, dsize);

    if (!dest) {
        FUZZ_ASSERT(ret == 0);
    } else if (!src) {
        FUZZ_ASSERT(ret == dlen);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
    } else {
        size_t len = strlen(src);
        FUZZ_ASSERT(ret == dlen + len);
        if (dlen < dsize) {
            size_t n = len < dsize - dlen - 1 ? len : dsize - dlen - 1;
            FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dlen);
            FUZZ_ASSERT(!memcmp(dest + dlen, src, n));
            FUZZ_ASSERT(dest[dlen + n] == '\0');
            FUZZ_ASSERT_UNCHANGED(orig, buf, dlen + n + 1, dsz);
        } else {
            FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
        }
    }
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
