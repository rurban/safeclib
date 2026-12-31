/* libFuzzer harness for strispassword_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

#ifndef SAFECLIB_DISABLE_EXTENSIONS
/* the documented rules, dest has dmax readable chars */
static int model(const char *dest, rsize_t dmax) {
    size_t i, lower = 0, upper = 0, digits = 0, specials = 0;
    if (dmax < SAFE_STR_PASSWORD_MIN_LENGTH ||
        dmax > SAFE_STR_PASSWORD_MAX_LENGTH)
        return 0;
    for (i = 0; i < dmax && dest[i]; i++) {
        char c = dest[i];
        if (c >= '0' && c <= '9')
            digits++;
        else if (c >= 'a' && c <= 'z')
            lower++;
        else if (c >= 'A' && c <= 'Z')
            upper++;
        else if (c > ' ' && c < 127)
            specials++;
        else
            return 0;
    }
    if (i == 0 || i == dmax) /* empty or unterminated */
        return 0;
    return i < SAFE_STR_PASSWORD_MAX_LENGTH && digits >= SAFE_STR_MIN_NUMBERS &&
           lower >= SAFE_STR_MIN_LOWERCASE && upper >= SAFE_STR_MIN_UPPERCASE &&
           specials >= SAFE_STR_MIN_SPECIALS;
}
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, SAFE_STR_PASSWORD_MAX_LENGTH + 4);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    int printable = fuzz_bool(&in);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *orig;
    const char *dest = buf;
    size_t i;
    bool ok;

    fuzz_init();
    if (printable) {
        /* mostly password chars, sometimes a space, DEL or NUL */
        for (i = 0; i < dsz; i++) {
            uint8_t c = (uint8_t)buf[i];
            buf[i] = c >= 0xfc ? '\0' : (char)(' ' + c % 96);
        }
    }
    orig = fuzz_dup(buf, dsz);
    if (mode == 0)
        dest = NULL;

    ok = strispassword_s(dest, dmax);

    if (!dest || dmax == 0 || dmax > RSIZE_MAX_STR)
        FUZZ_ASSERT(!ok);
    else
        FUZZ_ASSERT(ok == model(dest, dmax));
    FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
