/* strtok_s: any dest, a delim of up to 2 chars, *dmaxp <= sizeof dest;
   two calls, the tokens, the context pointer and *dmaxp against a model,
   dest[*dmaxp] never written, and ESUNTERM only for an unterminated dest
   with *dmaxp being its known size. */
#include "verify.h"
#include "str/strtok_s.c"

static int is_delim(const char *delim, char c) {
    return c == delim[0] || (delim[0] && c == delim[1]);
}

/* one call on m at *pos with *rem chars left: the token offset or -1 */
static int model(char *m, int *pos, rsize_t *rem, const char *delim, int unterm,
                 errno_t *err) {
    int p = *pos, tok = -1;
    rsize_t r = *rem;
    *err = 0;
    while (r && m[p]) {
        p++;
        r--;
        if (!is_delim(delim, m[p - 1])) {
            tok = p - 1;
            break;
        }
    }
    while (tok >= 0 && r && m[p]) {
        if (is_delim(delim, m[p])) {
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
        *pos = -1;
        *rem = 0;
        return -1;
    }
    *pos = p;
    *rem = r;
    return tok;
}

int main(void) {
    char dest[4];
    char m[4];
    char delim[3];
    rsize_t dmax = NONDET_UINT(4);
    rsize_t rem, mrem;
    char *ptr = NULL, *tok;
    int pos = 0, mtok;
    errno_t err;
    size_t i;

    NONDET_ARRAY(dest, "a,b");
    NONDET_ARRAY(delim, ",");
    delim[2] = '\0';
    ASSUME(dmax >= 1 && dmax <= sizeof(dest));
    memcpy(m, dest, sizeof(dest));
    rem = mrem = dmax;

    /* the first call knows the size of dest */
    tok = strtok_s(dest, &rem, delim, &ptr);
    mtok = model(m, &pos, &mrem, delim, dmax == sizeof(dest), &err);
    assert(tok == (mtok < 0 ? NULL : dest + mtok));
    assert(errno == err);
    assert(rem == mrem);
    assert(ptr == (pos < 0 ? NULL : dest + pos));
    for (i = 0; i < sizeof(dest); i++)
        assert(dest[i] == m[i]);

    if (!err && rem) {
        tok = strtok_s(NULL, &rem, delim, &ptr);
        mtok = model(m, &pos, &mrem, delim, 0, &err);
        assert(tok == (mtok < 0 ? NULL : dest + mtok));
        assert(errno == err);
        assert(rem == mrem);
        assert(ptr == dest + pos);
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == m[i]);
    }
    return 0;
}
