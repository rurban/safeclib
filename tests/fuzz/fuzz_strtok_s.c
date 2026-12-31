/* libFuzzer harness for strtok_s, see fuzz.h. Tokenizes the whole dest
   with the context pointer and *dmaxp, compared to a model tokenizer.
   dest[dmax] is never accessed, and ESUNTERM is only returned when dmax is
   the known size of dest.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

/* c is in delim: 1, not: 0, delim too long: -1 */
static int in_delim(const char *delim, char c) {
    size_t k;
    for (k = 0; delim[k]; k++) {
        if (k == STRTOK_DELIM_MAX_LEN)
            return -1;
        if (delim[k] == c)
            return 1;
    }
    return 0;
}

#define NOPOS ((size_t)-1)

/* One strtok_s call on m at *pos with *rem chars left. Returns the token
   offset or -1, sets *err to the errno, updates *pos and *rem as the
   context pointer and *dmaxp. unterm: *rem is the known size of dest. */
static long model_tok(char *m, size_t *pos, size_t *rem, const char *delim,
                      int unterm, errno_t *err) {
    size_t p = *pos, r = *rem;
    long tok = -1;
    int d;

    *err = 0;
    while (r && m[p]) {
        d = in_delim(delim, m[p]);
        if (d < 0)
            goto delim_err;
        p++;
        r--;
        if (!d) {
            tok = (long)p - 1;
            break;
        }
    }
    while (tok >= 0 && r && m[p]) {
        d = in_delim(delim, m[p]);
        if (d < 0)
            goto delim_err;
        if (d) {
            m[p] = '\0';
            *pos = p + 1;
            *rem = r - 1;
            return tok;
        }
        p++;
        r--;
    }
    if (r == 0 && unterm) {
        *err = ESUNTERM;
        *pos = NOPOS;
        *rem = 0;
        return -1;
    }
    *pos = p;
    *rem = r;
    return tok;
delim_err:
    m[p] = '\0';
    *err = ESUNTERM;
    *pos = NOPOS;
    *rem = 0;
    return -1;
}

/* a delimiter string, mostly short, sometimes longer than
   STRTOK_DELIM_MAX_LEN */
static char *fuzz_delim(fuzz_in *in) {
    size_t n = fuzz_op(in, 4) ? fuzz_size(in, 4) : fuzz_size(in, 20);
    return fuzz_str(in, n + 1, 1);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    unsigned mode = fuzz_op(&in, 10);
    int known = fuzz_bool(&in);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *delims[2];
    char *m = fuzz_dup(buf, dsz);
    char *dest = buf;
    char *ptr = (char *)&ptr; /* a sentinel: must be kept on errors */
    char *tok;
    rsize_t rem;
    size_t pos = 0, mrem, i;
    long mtok;
    errno_t err;

    fuzz_init();
    delims[0] = fuzz_delim(&in);
    delims[1] = fuzz_delim(&in);
    if (known && mode > 4 && dmax <= RSIZE_MAX_STR && fuzz_op(&in, 8) == 0)
        dmax += 1 + fuzz_size(&in, 4); /* exceeds the known size */
    rem = dmax;

    if (mode <= 3) {
        /* constraint violations, before touching dest, delim, *ptr */
        const char *delim = mode == 1 ? NULL : delims[0];
        char **ptrp = mode == 2 ? NULL : &ptr;
        rsize_t *dmaxp = mode == 0 ? NULL : &rem;
        if (mode == 3) {
            dest = NULL;
            ptr = NULL;
        }
        errno = 0;
        tok = strtok_s(dest, dmaxp, delim, ptrp);
        FUZZ_ASSERT(tok == NULL);
        FUZZ_ASSERT(errno == (dmax == 0 && mode ? ESZEROL : ESNULLP));
        FUZZ_ASSERT(ptr == (mode == 3 ? NULL : (char *)&ptr));
        FUZZ_ASSERT(rem == dmax);
        FUZZ_ASSERT(!memcmp(buf, m, dsz));
        goto done;
    }
    if (mode == 4) /* start with the context pointer */
        ptr = buf;

    for (i = 0; i < dsz + 3; i++) {
        const char *delim = delims[fuzz_bool(&in)];
        int first = i == 0;
        char *d = first && mode != 4 ? buf : NULL;
        rsize_t dmax1 = rem;
        int unterm = 0;

        errno = 0;
        if (first && known && mode != 4)
            tok = _strtok_s_chk(d, &rem, delim, &ptr, dsz);
        else
            tok = strtok_s(d, &rem, delim, &ptr);

        if (dmax1 == 0) {
            FUZZ_ASSERT(tok == NULL);
            FUZZ_ASSERT(errno == ESZEROL);
            FUZZ_ASSERT(rem == 0);
            FUZZ_ASSERT(!memcmp(buf, m, dsz));
            break;
        }
        if (first && d && known && dmax1 > dsz) {
            FUZZ_ASSERT(tok == NULL);
            FUZZ_ASSERT(errno == EOVERFLOW);
            FUZZ_ASSERT(rem == dmax1);
            FUZZ_ASSERT(ptr == (char *)&ptr);
            FUZZ_ASSERT(!memcmp(buf, m, dsz));
            break;
        }
        if (dmax1 > RSIZE_MAX_STR) {
            FUZZ_ASSERT(tok == NULL);
            FUZZ_ASSERT(errno == ESLEMAX);
            FUZZ_ASSERT(rem == dmax1);
            FUZZ_ASSERT(!memcmp(buf, m, dsz));
            break;
        }
        if (first && d && known)
            unterm = dmax1 == dsz;
        mrem = dmax1;
        mtok = model_tok(m, &pos, &mrem, delim, unterm, &err);

        FUZZ_ASSERT(tok == (mtok < 0 ? NULL : buf + mtok));
        FUZZ_ASSERT(errno == err);
        FUZZ_ASSERT(rem == mrem);
        FUZZ_ASSERT(ptr == (pos == NOPOS ? NULL : buf + pos));
        FUZZ_ASSERT(!memcmp(buf, m, dsz));
        if (err)
            break;
    }

done:
    free(delims[1]);
    free(delims[0]);
    free(m);
    free(buf);
    return 0;
}
