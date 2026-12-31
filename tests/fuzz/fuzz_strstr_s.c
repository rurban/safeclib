/* libFuzzer harness for strstr_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, 16);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    rsize_t slen = fuzz_dmax(&in, ssz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = fuzz_str(&in, ssz, fuzz_bool(&in));
    char *orig, *sorig;
    char *dest = buf;
    const char *src = ssz ? sbuf : "";
    char *sub = buf;
    char **substringp = &sub;
    size_t i, off;
    errno_t rc;

    fuzz_init();
    switch (mode) {
    case 0:
        dest = NULL;
        break;
    case 1:
        src = NULL;
        break;
    case 2:
        substringp = NULL;
        break;
    case 3: /* src inside dest, slen within dest */
        if (!dsz)
            break;
        off = fuzz_index(&in, dsz);
        src = buf + off;
        if (slen <= RSIZE_MAX_STR)
            slen = fuzz_index(&in, dsz - off + 1);
        break;
    case 4:
    case 5: /* src copied from a part of dest, likely found */
        if (!dsz || !ssz)
            break;
        off = fuzz_index(&in, dsz);
        for (i = 0; i < ssz && off + i < dsz; i++)
            sbuf[i] = buf[off + i];
        break;
    default:
        break;
    }
    orig = fuzz_dup(buf, dsz);
    sorig = fuzz_dup(sbuf, ssz);

    rc = strstr_s(dest, dmax, src, slen, substringp);

    if (!substringp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!dest || !src) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(sub == NULL);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(sub == NULL);
    } else if (dmax > RSIZE_MAX_STR || slen > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(sub == NULL);
    } else if (slen == 0 && *src && src != dest) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(sub == NULL);
    } else {
        /* the first match of the slen-bounded src in the dmax-bounded
           dest */
        size_t hl = strnlen(dest, dmax);
        size_t nl = strnlen(src, slen);
        char *p = NULL;
        if (slen > dmax && (nl > dmax || nl > hl))
            p = NULL;
        else if (!nl || src == dest)
            p = dest;
        else
            for (i = 0; i + nl <= hl; i++)
                if (!memcmp(dest + i, src, nl)) {
                    p = dest + i;
                    break;
                }
        FUZZ_ASSERT(rc == (p ? EOK : ESNOTFND));
        FUZZ_ASSERT(sub == p);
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
