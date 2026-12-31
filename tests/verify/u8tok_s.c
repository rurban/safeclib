/* u8tok_s: dest maybe unterminated, *dmaxp <= sizeof dest, dest size known
   or not, any delim of up to 2 bytes; two calls, each the token, *ptr,
   *dmaxp, errno and dest as by the strtok_s model, nothing past dmax read
   or written.
   SPDX-License-Identifier: MIT */
#include "verify.h"
#include "extu8/u8tok_s.c"

static int is_delim(char8_t c, const char8_t *delim) {
    size_t k;
    for (k = 0; delim[k]; k++)
        if (c == delim[k])
            return 1;
    return 0;
}

int main(void) {
    char8_t dest[4];
    char8_t m[4];
    char8_t orig[4];
    char8_t delim[3];
    rsize_t dmax = NONDET_UINT(4);
    const bool known = NONDET_BOOL(true);
    rsize_t dmaxv;
    char8_t *ptr = NULL;
    char8_t *tok;
    size_t pos = 0, call, i;

    NONDET_ARRAY(dest, {'a', ',', 'b', 0xa4});
    NONDET_ARRAY(delim, ",");
    ASSUME(dmax >= 1 && dmax <= sizeof(dest));
    delim[2] = '\0';
    memcpy(m, dest, sizeof(dest));
    memcpy(orig, dest, sizeof(dest));
    dmaxv = dmax;

    for (call = 0; call < 2; call++) {
        const rsize_t rem = dmaxv;
        size_t dlen = rem;
        char8_t *mtok = NULL;
        int err = 0, found = 0;

        errno = 0;
        tok = _u8tok_s_chk(call ? NULL : dest, &dmaxv, delim, &ptr,
                           known ? sizeof(dest) : BOS_UNKNOWN);
        if (rem == 0) {
            assert(!tok && errno == ESZEROL);
            break;
        }
        /* the model */
        i = pos;
        while (dlen && m[i] && !mtok) {
            if (!is_delim(m[i], delim))
                mtok = &m[i];
            i++;
            dlen--;
        }
        while (mtok && dlen && m[i]) {
            if (is_delim(m[i], delim)) {
                m[i] = '\0';
                found = 1;
                break;
            }
            i++;
            dlen--;
        }
        if (found) {
            i++;
            dlen--;
        } else if (!dlen && !call && known && dmax == sizeof(dest)) {
            err = ESUNTERM;
        }
        assert(errno == err);
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == m[i]);
        if (err) {
            assert(!tok && !ptr && dmaxv == 0);
            break;
        }
        assert(tok == (mtok ? dest + (mtok - m) : NULL));
        assert(ptr == dest + (dmax - dlen));
        assert(dmaxv == dlen);
        pos = dmax - dlen;
        if (!tok)
            break;
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
