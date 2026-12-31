/* wcstok_s: three calls on any dest contents, dmax <= the size of dest,
   any delimiters; the tokens, the context pointer and *dmaxp compared to a
   model, ESUNTERM only when dmax is the size of dest, and dest[dmax] is
   never accessed.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "wchar/wcstok_s.c"

static int in_delim(const wchar_t *delim, wchar_t c) {
    size_t k;
    for (k = 0; delim[k]; k++)
        if (delim[k] == c)
            return 1;
    return 0;
}

int main(void) {
    wchar_t dest[4];
    wchar_t m[4];
    wchar_t delim[3];
    wchar_t *ptr = NULL;
    wchar_t *tok;
    rsize_t dmax = NONDET_UINT(4);
    rsize_t rem;
    size_t pos = 0, r = 0, p, i, call;
    long mtok;
    int err, found;

    NONDET_ARRAY(dest, {L'a', L',', L'b', L'c'});
    NONDET_ARRAY(delim, L",");
    delim[2] = L'\0';
    ASSUME(dmax >= 1 && dmax <= 4);
    memcpy(m, dest, sizeof(dest));
    rem = dmax;

    for (call = 0; call < 3; call++) {
        if (rem == 0)
            break;
        errno = 0;
        tok = wcstok_s(call ? NULL : dest, &rem, delim, &ptr);

        /* the model */
        p = pos;
        r = call ? r : dmax;
        mtok = -1;
        err = 0;
        found = 0;
        while (r && m[p]) {
            int d = in_delim(delim, m[p]);
            p++;
            r--;
            if (!d) {
                mtok = (long)p - 1;
                break;
            }
        }
        while (mtok >= 0 && r && m[p]) {
            if (in_delim(delim, m[p])) {
                /* nulled, the context is after it */
                m[p] = L'\0';
                p++;
                r--;
                found = 1;
                break;
            }
            p++;
            r--;
        }
        if (!found && r == 0 && call == 0 && dmax == 4) {
            /* unterminated in the known size of dest */
            err = ESUNTERM;
            mtok = -1;
        }

        assert(errno == err);
        if (err) {
            assert(tok == NULL);
            assert(ptr == NULL);
            assert(rem == 0);
            break;
        }
        assert(tok == (mtok < 0 ? NULL : dest + mtok));
        assert(ptr == dest + p);
        assert(rem == r);
        pos = p;
        if (!tok)
            break;
    }
    for (i = 0; i < 4; i++)
        assert(dest[i] == m[i]);
    return 0;
}
