/* libFuzzer harness for getenv_s, see fuzz.h. Known names with fuzzed
   values and fuzzed names, compared to getenv(), with dest NULL or of
   sizes around the value length.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_IO
    static const char *const names[] = {"SAFEC_FUZZ_V", "SAFEC_FUZZ_E",
                                        "SAFEC_FUZZ_UNSET", "PATH"};
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 10);
    size_t vsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    char *value = fuzz_str(&in, vsz + 1, 1);
    char *nbuf = NULL;
    const char *name;
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *orig = fuzz_dup(buf, dsz);
    char *dest = buf;
    size_t len = (size_t)-1, *lenp = fuzz_bool(&in) ? NULL : &len;
    const char *v;
    size_t off;
    errno_t rc;

    fuzz_init();
    setenv("SAFEC_FUZZ_V", value, 1);
    setenv("SAFEC_FUZZ_E", "", 1);
    if (fuzz_bool(&in)) {
        name = names[fuzz_op(&in, 4)];
    } else {
        nbuf = fuzz_str(&in, fuzz_size(&in, 16) + 1, 1);
        name = nbuf;
    }
    switch (mode) {
    case 0:
        name = NULL;
        break;
    case 1: /* only the length */
        dest = NULL;
        dmax = 0;
        break;
    case 2:
        dest = NULL;
        break;
    default:
        break;
    }

    rc = getenv_s(lenp, dest, dmax, name);

    if (dest && dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(len == (lenp ? 0 : (size_t)-1));
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));
    } else if (!dest && dmax) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(len == (lenp ? 0 : (size_t)-1));
    } else if (!name) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(len == (lenp ? 0 : (size_t)-1));
        for (off = 0; dest && off < dmax; off++)
            FUZZ_ASSERT(dest[off] == '\0');
    } else if (!(v = getenv(name))) {
        FUZZ_ASSERT(rc == -1);
        FUZZ_ASSERT(len == (lenp ? 0 : (size_t)-1));
        for (off = 0; dest && off < dmax; off++)
            FUZZ_ASSERT(dest[off] == '\0');
    } else {
        size_t vlen = strlen(v);
        if (dmax && vlen >= dmax) {
            FUZZ_ASSERT(rc == ESNOSPC);
            FUZZ_ASSERT(len == (lenp ? 0 : (size_t)-1));
            for (off = 0; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
        } else {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(len == (lenp ? vlen : (size_t)-1));
            if (dest && dmax) {
                FUZZ_ASSERT(!memcmp(dest, v, vlen + 1));
#ifdef SAFECLIB_STR_NULL_SLACK
                for (off = vlen; off < dmax; off++)
                    FUZZ_ASSERT(dest[off] == '\0');
#endif
            }
        }
    }
    if (dest && dmax <= RSIZE_MAX_STR)
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
    else
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));

    free(nbuf);
    free(orig);
    free(buf);
    free(value);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
