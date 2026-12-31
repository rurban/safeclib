/* sscanf_s "%s%c" on any input of up to 3 chars, any size 1..3 of the %s
   buffer: the token and the following char like libc, EOF on an empty
   input, ESNOSPC with only the chars that fit and a NUL for a too long
   token, nothing written past the size. */
#include "verify.h"
#include "io/sscanf_s.c"
#include "io/safec_vfscanf_s.c"
#include "io/safec_shgetc.c"
#include "io/safec_intscan.c"
#include "io/safec_floatscan.c"

static int isws(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' ||
           c == '\r';
}

int main(void) {
    char src[4];
    char dest[3], orig[3];
    char c = 'q';
    rsize_t dsz = NONDET_UINT(3);
    size_t i, j, len;
    int rc;

    NONDET_ARRAY(src, " ab");
    NONDET_ARRAY(dest, "xyz");
    src[3] = '\0';
    ASSUME(dsz >= 1 && dsz <= sizeof(dest));
    memcpy(orig, dest, sizeof(dest));

    rc = sscanf_s(src, "%s%c", dest, dsz, &c, (rsize_t)1);

    /* the model: whitespace, then the token src[i, j) */
    for (i = 0; src[i] && isws(src[i]); i++)
        ;
    for (j = i; src[j] && !isws(src[j]); j++)
        ;
    len = j - i;
    if (!len) {
        assert(rc == EOF);
        assert(c == 'q');
        for (i = 0; i < sizeof(dest); i++)
            assert(dest[i] == orig[i]);
    } else if (len >= dsz) {
        assert(rc == EOF);
        assert(errno == ESNOSPC);
        for (j = 0; j + 1 < dsz; j++)
            assert(dest[j] == src[i + j]);
        assert(dest[dsz - 1] == '\0');
        assert(c == 'q');
    } else {
        for (j = 0; j < len; j++)
            assert(dest[j] == src[i + j]);
        assert(dest[len] == '\0');
        if (src[i + len]) {
            assert(rc == 2);
            assert(c == src[i + len]);
        } else {
            assert(rc == 1);
            assert(c == 'q');
        }
    }
    for (i = dsz; i < sizeof(dest); i++)
        assert(dest[i] == orig[i]);
    return 0;
}
