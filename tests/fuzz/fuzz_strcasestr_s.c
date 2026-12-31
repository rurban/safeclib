/* libFuzzer harness for strcasestr_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* strcasestr */
#endif
#include "fuzz.h"
#include <ctype.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, 8);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 10);
    unsigned smode = fuzz_op(&in, 8);
    rsize_t slen;
    char *dest = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = fuzz_str(&in, ssz, fuzz_bool(&in));
    const char *src = sbuf;
    char *d = dest;
    char *sub = (char *)"x";
    char **subp = &sub;
    errno_t rc;

    fuzz_init();
    /* src is read up to slen or its NUL: slen <= ssz, or src terminated */
    if (smode == 0)
        slen = RSIZE_MAX_STR + 1;
    else if (smode == 1)
        slen = ssz + fuzz_size(&in, FUZZ_MAX_SIZE);
    else
        slen = fuzz_index(&in, ssz + 1);
    if (slen > ssz && ssz)
        sbuf[ssz - 1] = '\0';
    if (!ssz)
        src = "";
    if (mode == 0)
        d = NULL;
    else if (mode == 1)
        src = NULL;
    else if (mode == 2)
        subp = NULL;
    else if (mode == 3 && slen <= dsz)
        src = d; /* the same string, dest is read up to slen */

    rc = strcasestr_s(d, dmax, src, slen, subp);

    if (!subp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!d || !src) {
        FUZZ_ASSERT(rc == ESNULLP && sub == NULL);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL && sub == NULL);
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX && sub == NULL);
    } else if (slen > dmax) {
        FUZZ_ASSERT(rc == (slen > RSIZE_MAX_STR ? ESLEMAX : ESNOTFND));
        FUZZ_ASSERT(sub == NULL);
    } else if (slen == 0) {
        FUZZ_ASSERT(rc == ESZEROL && sub == NULL);
    } else {
        size_t m = strnlen(src, slen);
        size_t p, k;
        char *expect = NULL;
        if (!m || src == d) {
            expect = d;
        } else {
            /* the first match of src[0, m) within dest[0, dmax) */
            for (p = 0; p < dmax && d[p]; p++) {
                for (k = 0; k < m && p + k < dmax && d[p + k]; k++)
                    if (toupper((unsigned char)d[p + k]) !=
                        toupper((unsigned char)src[k]))
                        break;
                if (k == m) {
                    expect = d + p;
                    break;
                }
            }
        }
        FUZZ_ASSERT(rc == (expect ? EOK : ESNOTFND));
        FUZZ_ASSERT(sub == expect);
        if (src != d && strnlen(d, dmax) < dmax) {
            char *needle = (char *)malloc(m + 1);
            if (!needle)
                abort();
            memcpy(needle, src, m);
            needle[m] = '\0';
            FUZZ_ASSERT(expect == strcasestr(d, needle));
            free(needle);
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
