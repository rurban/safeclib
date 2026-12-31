/* libFuzzer harness for u8tok_s, see fuzz.h. Tokenizes the whole dest, which
   may be unterminated, against a model, checking every returned token, the
   updated *dmaxp and *ptr, the errno, and that nothing past dmax is touched.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

#ifdef SAFECLIB_ENABLE_U8
/* 1 if c is in delim, 0 if not, -1 if delim was found to be longer than
   STRTOK_DELIM_MAX_LEN before a match */
static int is_delim(char8_t c, const char8_t *delim) {
    size_t k;
    for (k = 0; delim[k]; k++) {
        if (k == STRTOK_DELIM_MAX_LEN)
            return -1;
        if (c == delim[k])
            return 1;
    }
    return 0;
}

typedef struct {
    char8_t *tok;
    char8_t *ptr;
    rsize_t dmax;
    int err;
} tok_result;

/* the model of one call on the buffer m, starting at offset pos with rem
   bytes left. first: dest was given. known: dmax is the size of dest. */
static tok_result tok_model(char8_t *m, size_t pos, rsize_t rem,
                            const char8_t *delim, int first, int known) {
    tok_result r = {NULL, NULL, 0, 0};
    size_t i = pos;
    rsize_t dlen = rem;
    char8_t *tok = NULL;
    int d;

    while (dlen && m[i] && !tok) {
        d = is_delim(m[i], delim);
        if (d < 0)
            goto unterm;
        if (!d)
            tok = &m[i];
        i++;
        dlen--;
    }
    while (tok && dlen && m[i]) {
        d = is_delim(m[i], delim);
        if (d < 0)
            goto unterm;
        if (d) {
            m[i] = '\0';
            r.tok = tok;
            r.ptr = &m[i + 1];
            r.dmax = dlen - 1;
            return r;
        }
        i++;
        dlen--;
    }
    if (!dlen && first && known) {
        r.err = ESUNTERM;
        return r;
    }
    r.tok = tok;
    r.ptr = &m[i];
    r.dmax = dlen;
    return r;
unterm:
    m[i] = '\0';
    r.err = ESUNTERM;
    return r;
}
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    /* mostly at most STRTOK_DELIM_MAX_LEN */
    size_t dlsz = fuzz_size(&in, STRTOK_DELIM_MAX_LEN + 4);
    const unsigned mode = fuzz_op(&in, 16);
    /* the size of dest is known to the callee */
    const int known = fuzz_bool(&in);
    /* dest may be unterminated: it is not read past dmax */
    char8_t *buf = u8b_str(&in, dsz, fuzz_bool(&in));
    char8_t *delim = (char8_t *)fuzz_str(&in, dlsz + 1, 1);
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    char8_t *m = (char8_t *)fuzz_dup(buf, dsz);
    const size_t destbos = known ? dsz : BOS_UNKNOWN;
    char8_t *ptr = (char8_t *)delim; /* not NULL */
    char8_t *tok;
    rsize_t dmaxv = dmax;
    rsize_t calls;

    fuzz_init();
    switch (mode) {
    case 0:
        errno = 0;
        tok = _u8tok_s_chk(buf, U8B_NULL(rsize_t *), delim, &ptr, destbos);
        FUZZ_ASSERT(!tok && errno == ESNULLP);
        break;
    case 1:
        errno = 0;
        tok =
            _u8tok_s_chk(buf, &dmaxv, U8B_NULL(const char8_t *), &ptr, destbos);
        FUZZ_ASSERT(!tok && (errno == ESNULLP || errno == ESZEROL));
        break;
    case 2:
        errno = 0;
        tok = _u8tok_s_chk(buf, &dmaxv, delim, U8B_NULL(char8_t **), destbos);
        FUZZ_ASSERT(!tok && (errno == ESNULLP || errno == ESZEROL));
        break;
    case 3: /* no dest and no context */
        ptr = NULL;
        errno = 0;
        tok = _u8tok_s_chk(U8B_NULL(char8_t *), &dmaxv, delim, &ptr, destbos);
        FUZZ_ASSERT(!tok && (errno == ESNULLP || errno == ESZEROL));
        break;
    default:
        /* the first call with dest, then the continuation calls with NULL,
           until no token is returned */
        for (calls = 0; calls <= dsz + 1; calls++) {
            const int first = calls == 0;
            tok_result r;
            const rsize_t rem = dmaxv;
            const size_t pos = first ? 0 : (size_t)(ptr - buf);
            errno = 0;
            tok = _u8tok_s_chk(first ? buf : NULL, &dmaxv, delim, &ptr,
                               first ? destbos : BOS_UNKNOWN);
            if (rem == 0) {
                FUZZ_ASSERT(!tok && errno == ESZEROL);
                FUZZ_ASSERT(dmaxv == 0);
                break;
            }
            if (rem > RSIZE_MAX_STR || (first && known && rem > dsz)) {
                FUZZ_ASSERT(!tok);
                FUZZ_ASSERT(errno ==
                            (rem > dsz && known ? EOVERFLOW : ESLEMAX));
                FUZZ_ASSERT(dmaxv == rem);
                break;
            }
            FUZZ_ASSERT(pos + rem == dmax);
            r = tok_model(m, pos, rem, delim, first, known && dmax == dsz);
            FUZZ_ASSERT(!memcmp(buf, m, dsz));
            FUZZ_ASSERT(errno == r.err);
            if (r.err) {
                FUZZ_ASSERT(!tok && !ptr && dmaxv == 0);
                break;
            }
            FUZZ_ASSERT(tok == (r.tok ? buf + (r.tok - m) : NULL));
            FUZZ_ASSERT(ptr == buf + (r.ptr - m));
            FUZZ_ASSERT(dmaxv == r.dmax);
            if (!tok)
                break;
        }
        FUZZ_ASSERT(calls <= dsz + 1);
        break;
    }
    FUZZ_ASSERT_UNCHANGED(orig, buf, dmax < dsz ? dmax : dsz, dsz);
    if (mode < 4 || dmax == 0 || dmax > dsz)
        FUZZ_ASSERT(!memcmp(buf, orig, dsz));

    free(m);
    free(orig);
    free(delim);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
