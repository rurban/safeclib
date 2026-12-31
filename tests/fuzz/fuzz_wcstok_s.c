/* libFuzzer harness for wcstok_s, see fuzz.h. Tokenizes the whole dest
   with the context pointer and *dmaxp, compared to a model tokenizer.
   dest[dmax] is never accessed, and ESUNTERM is only returned when dmax is
   the known size of dest.
   SPDX-License-Identifier: MIT */
#include "fuzz_wchar.h"

#ifndef SAFECLIB_DISABLE_WCHAR
/* c is in delim: 1, not: 0, delim too long: -1 */
static int in_delim(const wchar_t *delim, wchar_t c) {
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

/* One wcstok_s call on m at *pos with *rem wide chars left. Returns the
   token offset or -1, sets *err to the errno, updates *pos and *rem as the
   context pointer and *dmaxp. unterm: *rem is the known size of dest. */
static long model_tok(wchar_t *m, size_t *pos, size_t *rem,
                      const wchar_t *delim, int unterm, errno_t *err) {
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
            m[p] = L'\0';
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
    m[p] = L'\0';
    *err = ESUNTERM;
    *pos = NOPOS;
    *rem = 0;
    return -1;
}

/* a delimiter string, mostly short, sometimes longer than
   STRTOK_DELIM_MAX_LEN */
static wchar_t *fuzz_delim(fuzz_in *in) {
    size_t n = fuzz_op(in, 4) ? fuzz_size(in, 4) : fuzz_size(in, 20);
    return fuzz_wcs(in, n + 1, 1);
}
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_WCHAR
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    unsigned mode = fuzz_op(&in, 10);
    int known = fuzz_bool(&in);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    wchar_t *buf = fuzz_wcs(&in, dsz, fuzz_bool(&in));
    wchar_t *delims[2];
    wchar_t *m = (wchar_t *)fuzz_dup(buf, dsz * sizeof(wchar_t));
    wchar_t *dest = buf;
    wchar_t *ptr = (wchar_t *)&ptr; /* a sentinel: must be kept on errors */
    wchar_t *tok;
    rsize_t rem;
    size_t pos = 0, mrem, i;
    long mtok;
    errno_t err;

    fuzz_wchar_init();
    delims[0] = fuzz_delim(&in);
    delims[1] = fuzz_delim(&in);
    /* exceeds the known size, only passed with dest to the first call */
    if (known && mode != 4 && dmax <= RSIZE_MAX_WSTR && fuzz_op(&in, 8) == 0)
        dmax += 1 + fuzz_size(&in, 4);
    rem = dmax;

    if (mode <= 3) {
        /* constraint violations, before touching dest, delim, *ptr */
        const wchar_t *delim = mode == 1 ? NULL : delims[0];
        wchar_t **ptrp = mode == 2 ? NULL : &ptr;
        rsize_t *dmaxp = mode == 0 ? NULL : &rem;
        if (mode == 3) {
            dest = NULL;
            ptr = NULL;
        }
        errno = 0;
        tok = wcstok_s(dest, dmaxp, delim, ptrp);
        FUZZ_ASSERT(tok == NULL);
        if (mode && dmax == 0)
            FUZZ_ASSERT(errno == ESZEROL);
        else if (mode && dmax > RSIZE_MAX_WSTR)
            FUZZ_ASSERT(errno == ESLEMAX);
        else
            FUZZ_ASSERT(errno == ESNULLP);
        FUZZ_ASSERT(ptr == (mode == 3 ? NULL : (wchar_t *)&ptr));
        FUZZ_ASSERT(rem == dmax);
        FUZZ_WUNCHANGED(m, buf, 0, dsz);
        goto done;
    }
    if (mode == 4) /* start with the context pointer */
        ptr = buf;

    for (i = 0; i < dsz + 3; i++) {
        const wchar_t *delim = delims[fuzz_bool(&in)];
        int first = i == 0;
        wchar_t *d = first && mode != 4 ? buf : NULL;
        rsize_t dmax1 = rem;
        int unterm = 0;

        errno = 0;
        if (first && known && mode != 4)
            tok = _wcstok_s_chk(d, &rem, delim, &ptr, dsz * sizeof(wchar_t));
        else
            tok = wcstok_s(d, &rem, delim, &ptr);

        if (dmax1 == 0) {
            FUZZ_ASSERT(tok == NULL);
            FUZZ_ASSERT(errno == ESZEROL);
            FUZZ_ASSERT(rem == 0);
            FUZZ_WUNCHANGED(m, buf, 0, dsz);
            break;
        }
        if (dmax1 > RSIZE_MAX_WSTR) {
            FUZZ_ASSERT(tok == NULL);
            FUZZ_ASSERT(errno == ESLEMAX);
            FUZZ_ASSERT(rem == dmax1);
            FUZZ_WUNCHANGED(m, buf, 0, dsz);
            break;
        }
        if (first && d && known && dmax1 > dsz) {
            FUZZ_ASSERT(tok == NULL);
            FUZZ_ASSERT(errno == EOVERFLOW);
            FUZZ_ASSERT(rem == dmax1);
            FUZZ_ASSERT(ptr == (wchar_t *)&ptr);
            FUZZ_WUNCHANGED(m, buf, 0, dsz);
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
        FUZZ_WUNCHANGED(m, buf, 0, dsz);
        if (err)
            break;
    }

done:
    free(delims[1]);
    free(delims[0]);
    free(m);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
