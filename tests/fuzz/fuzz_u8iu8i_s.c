/* libFuzzer harness for u8iu8i_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, 16);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    rsize_t slen = fuzz_dmax(&in, ssz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    /* both are read up to the NUL or dmax/slen bytes: unterminated is
       fine. src is read at *src also with slen 0. */
    char8_t *dest = fuzz_u8text(&in, dsz, fuzz_bool(&in), 1);
    char8_t *src = fuzz_u8text(&in, ssz ? ssz : 1, fuzz_bool(&in), 1);
    char8_t *dorig, *sorig;
    char8i_t *sub = (char8i_t *)"";
    errno_t rc;

    fuzz_init();
    if (!ssz && slen <= RSIZE_MAX_STR)
        slen = 0;
    /* src inside dest mostly */
    if (fuzz_bool(&in) && ssz && dsz) {
        size_t off = fuzz_index(&in, dsz);
        size_t n = fuzz_index(&in, dsz - off < ssz ? dsz - off : ssz) + 1;
        memcpy(dest + off, src, n);
    }
    if (mode == 3)
        src[0] = '\0';
    dorig = (char8_t *)fuzz_dup(dest, dsz);
    sorig = (char8_t *)fuzz_dup(src, ssz ? ssz : 1);
    {
        char8i_t *dp = mode == 0 ? NULL : (char8i_t *)dest;
        const char8i_t *sp = mode == 1 ? NULL : (const char8i_t *)src;
        char8i_t **subp = mode == 2 ? NULL : &sub;
        rc = u8iu8i_s(dp, dmax, sp, slen, subp);
    }

    FUZZ_ASSERT(!memcmp(dest, dorig, dsz));
    FUZZ_ASSERT(!memcmp(src, sorig, ssz ? ssz : 1));
    if (mode <= 2) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(mode == 2 || sub == NULL);
    } else if (dmax == 0 || dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == (dmax ? ESLEMAX : ESZEROL));
        FUZZ_ASSERT(sub == NULL);
    } else if (slen > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(sub == NULL);
    } else {
        /* the byte search model on the bounded strings */
        size_t dlen = strnlen((const char *)dest, dmax);
        size_t len = strnlen((const char *)src, slen);
        size_t p;
        if (!*src) {
            /* "" is found at dest, also with slen 0 */
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(sub == (char8i_t *)dest);
        } else if (slen == 0) {
            FUZZ_ASSERT(rc == ESZEROL);
            FUZZ_ASSERT(sub == NULL);
        } else {
            for (p = 0; p + len <= dlen; p++)
                if (!memcmp(dest + p, src, len))
                    break;
            if (p + len <= dlen) {
                FUZZ_ASSERT(rc == EOK);
                FUZZ_ASSERT(sub == (char8i_t *)dest + p);
            } else {
                FUZZ_ASSERT(rc == ESNOTFND);
                FUZZ_ASSERT(sub == NULL);
            }
        }
    }

    free(sorig);
    free(dorig);
    free(src);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
