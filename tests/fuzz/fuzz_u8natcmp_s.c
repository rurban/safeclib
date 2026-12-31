/* libFuzzer harness for u8natcmp_s and u8natfccmp_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"
#include <ctype.h>

#ifdef SAFECLIB_ENABLE_U8
static errno_t natcmp(int fold, const char8_t *dest, rsize_t dmax,
                      const char8_t *src, int *resultp) {
    return fold ? u8natfccmp_s(dest, dmax, src, resultp)
                : u8natcmp_s(dest, dmax, src, resultp);
}

/* P + n + S, P and S without digits and spaces, n without leading zeros */
static char8_t *natstr(const char *p, unsigned n, const char *s) {
    size_t len = strlen(p) + 12 + strlen(s);
    char8_t *str = (char8_t *)malloc(len);
    if (!str)
        abort();
    snprintf((char *)str, len, "%s%u%s", p, n, s);
    return str;
}
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 8);
    int fold = fuzz_bool(&in);
    int result = 7, result2 = 7;
    errno_t rc;

    fuzz_init();
    if (mode == 0) {
        /* natural order of numbers with a common prefix and suffix */
        static const char *const pre[] = {"", "a", "x-", "file", "\xc3\xa4"};
        static const char *const suf[] = {"", "b", ".txt", "\xe2\x82\xac"};
        const char *p = pre[fuzz_index(&in, 5)];
        const char *s = suf[fuzz_index(&in, 4)];
        unsigned n1 = fuzz_u16(&in), n2 = fuzz_u16(&in);
        char8_t *dest = natstr(p, n1, s);
        char8_t *src = natstr(p, n2, s);
        size_t dlen = strlen((const char *)dest);
        char8_t *d = (char8_t *)fuzz_dup(dest, dlen + 1);
        free(dest);
        if (fold && *src)
            src[0] = (char8_t)toupper(src[0]);
        rc = natcmp(fold, d, dlen + 1, src, &result);
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(u8a_sign(result) == (n1 > n2) - (n1 < n2));
        free(src);
        free(d);
    } else if (mode <= 3) {
        /* NULL pointers, dmax 0 or too large */
        char8_t buf[2] = "a";
        int *rp = mode == 1 ? NULL : &result;
        const char8_t *dp = mode == 2 ? NULL : buf;
        rsize_t dmax = mode == 3 ? fuzz_dmax(&in, 0, RSIZE_MAX_STR) : 2;
        char8_t *hp = (char8_t *)fuzz_dup(buf, 2);
        rc = natcmp(fold, mode == 3 ? hp : dp, dmax, buf, rp);
        if (mode == 3)
            FUZZ_ASSERT(rc == (dmax ? ESLEMAX : ESZEROL));
        else
            FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(mode == 1 || result == 0);
        free(hp);
    } else {
        size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
        size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
        rsize_t dmax = dsz ? 1 + fuzz_index(&in, dsz) : 0;
        /* dest is read up to the NUL or dmax bytes: unterminated is fine */
        char8_t *dest = fuzz_u8text(&in, dsz, fuzz_bool(&in), 1);
        /* src is a string: ssz 0 is "" */
        char8_t *src = fuzz_u8text(&in, ssz ? ssz : 1, 1, 1);
        char8_t *orig, *d;
        size_t dlen;
        if (!dsz) {
            free(src);
            free(dest);
            return 0;
        }
        /* a common prefix mostly */
        if (fuzz_bool(&in)) {
            size_t n = fuzz_index(&in, (ssz < dsz ? ssz : dsz) + 1);
            memcpy(dest, src, n);
        }
        orig = (char8_t *)fuzz_dup(dest, dsz);
        rc = natcmp(fold, dest, dmax, src, &result);
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
        /* reflexive: dest equals its first dmax bytes */
        d = u8a_cstr(dest, dmax);
        dlen = strlen((const char *)d);
        rc = natcmp(fold, dest, dmax, d, &result2);
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(result2 == 0);
        if (dlen < dmax) {
            /* the same result with an exact dest, and antisymmetric */
            rc = natcmp(fold, d, dlen + 1, src, &result2);
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(u8a_sign(result2) == u8a_sign(result));
            rc = natcmp(fold, src, strlen((const char *)src) + 1, d, &result2);
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(u8a_sign(result2) == -u8a_sign(result));
        }
        free(d);
        free(orig);
        free(src);
        free(dest);
    }
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
