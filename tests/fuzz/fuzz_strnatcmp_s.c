/* libFuzzer harness for strnatcmp_s and strnatcasecmp_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"
#include <ctype.h>

#ifndef SAFECLIB_DISABLE_EXTENSIONS
/* the natural order of strings without digits: spaces are skipped, the
   comparison stops after dmax chars of a */
static int model_nodigits(const char *a, size_t na, const char *b, int fold) {
    size_t i = 0, j = 0;
    while (i < na) {
        int ca = (unsigned char)a[i], cb = (unsigned char)b[j];
        while (isspace(ca)) {
            if (++i >= na)
                return 0;
            ca = (unsigned char)a[i];
        }
        while (isspace(cb))
            cb = (unsigned char)b[++j];
        if (!ca && !cb)
            return 0;
        if (fold) {
            ca = toupper(ca);
            cb = toupper(cb);
        }
        if ((char)ca != (char)cb)
            return (char)ca < (char)cb ? -1 : 1;
        i++;
        j++;
    }
    return 0;
}

static int has_digit(const char *s, size_t n) {
    size_t i;
    for (i = 0; i < n && s[i]; i++)
        if (isdigit((unsigned char)s[i]))
            return 1;
    return 0;
}

/* a non-empty run of digits without a leading 0 and nothing else */
static int is_number(const char *s, size_t n) {
    size_t i;
    if (!n || s[0] < '1' || s[0] > '9')
        return 0;
    for (i = 0; i < n && s[i]; i++)
        if (!isdigit((unsigned char)s[i]))
            return 0;
    return i < n && i <= 18;
}

static int cmp(const char *a, rsize_t na, const char *b, int fold) {
    int r = 42;
    errno_t rc =
        fold ? strnatcasecmp_s(a, na, b, &r) : strnatcmp_s(a, na, b, &r);
    FUZZ_ASSERT(rc == EOK);
    FUZZ_ASSERT(r == -1 || r == 0 || r == 1);
    return r;
}

/* the digits of the alphabet are rare, so mostly use 0-9, a, A and space */
static char *nat_str(fuzz_in *in, size_t n, int terminate) {
    static const char alpha[] = "0123456789 aA0";
    char *p = fuzz_str(in, n, terminate);
    size_t i;
    for (i = 0; i < n; i++)
        if ((uint8_t)p[i] & 1)
            p[i] = alpha[((uint8_t)p[i] >> 1) % (sizeof(alpha) - 1)];
    if (terminate && n)
        p[n - 1] = '\0';
    return p;
}
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    int fold = fuzz_bool(&in);
    int nat = fuzz_bool(&in);
    char *dbuf = nat ? nat_str(&in, dsz, fuzz_bool(&in))
                     : fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = nat ? nat_str(&in, ssz, 1) : fuzz_str(&in, ssz, 1);
    char *orig = fuzz_dup(dbuf, dsz);
    char *sorig = fuzz_dup(sbuf, ssz);
    const char *dest = dbuf;
    const char *src = ssz ? sbuf : "";
    int r = 42;
    int *resultp = &r;
    errno_t rc;

    fuzz_init();
    /* src is terminated: its size is unknown to the library */
    switch (mode) {
    case 0:
        dest = NULL;
        break;
    case 1:
        src = NULL;
        break;
    case 2:
        resultp = NULL;
        break;
    case 3: /* the same string */
        src = dest;
        if (dsz && strnlen(dest, dsz) == dsz) {
            dbuf[dsz - 1] = '\0';
            orig[dsz - 1] = '\0';
        }
        if (!dsz)
            src = "";
        break;
    default:
        break;
    }

    rc = fold ? strnatcasecmp_s(dest, dmax, src, resultp)
              : strnatcmp_s(dest, dmax, src, resultp);

    if (!resultp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!dest || !src) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(r == 0);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(r == 0);
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(r == 0);
    } else {
        size_t dlen = strnlen(dest, dmax);
        size_t slen = strlen(src);
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(r == -1 || r == 0 || r == 1);
        if (mode == 3 && dlen < dmax)
            FUZZ_ASSERT(r == 0);
        if (!has_digit(dest, dmax) && !has_digit(src, slen + 1))
            FUZZ_ASSERT(r == model_nodigits(dest, dmax, src, fold));
        if (dlen < dmax && is_number(dest, dmax) && is_number(src, slen + 1)) {
            unsigned long long a = strtoull(dest, NULL, 10);
            unsigned long long b = strtoull(src, NULL, 10);
            FUZZ_ASSERT(r == (a < b ? -1 : a > b ? 1 : 0));
        }
        if (dlen < dmax) {
            /* both terminated: antisymmetric, and equal to a copy */
            char *d2 = fuzz_dup(dest, dlen + 1);
            FUZZ_ASSERT(cmp(src, slen + 1, dest, fold) == -r);
            FUZZ_ASSERT(cmp(dest, dlen + 1, d2, fold) == 0);
            free(d2);
        }
    }
    FUZZ_ASSERT_UNCHANGED(orig, dbuf, 0, dsz);
    FUZZ_ASSERT_UNCHANGED(sorig, sbuf, 0, ssz);

    free(sorig);
    free(orig);
    free(sbuf);
    free(dbuf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
