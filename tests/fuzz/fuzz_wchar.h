/* Shared helpers for the libFuzzer harnesses of the wchar_t and multibyte
   conversion functions in src/wchar, see fuzz.h.
   SPDX-License-Identifier: MIT */
#ifndef FUZZ_WCHAR_H
#define FUZZ_WCHAR_H

#include "fuzz.h"
#ifndef SAFECLIB_DISABLE_WCHAR
#include <errno.h>
#include <limits.h>
#include <locale.h>

/* elements [from, to) of the wchar_t arrays cur and orig are equal */
#define FUZZ_WUNCHANGED(orig, cur, from, to)                                   \
    do {                                                                       \
        size_t _wfrom = (from), _wto = (to);                                   \
        if (_wfrom < _wto)                                                     \
            FUZZ_ASSERT(!memcmp((orig) + _wfrom, (cur) + _wfrom,               \
                                (_wto - _wfrom) * sizeof(wchar_t)));           \
    } while (0)

/* elements [from, to) of p are 0 */
static inline int fuzz_wzero(const wchar_t *p, size_t from, size_t to) {
    for (; from < to; from++)
        if (p[from])
            return 0;
    return 1;
}

/* bytes [from, to) of p are 0 */
static inline int fuzz_zero(const char *p, size_t from, size_t to) {
    for (; from < to; from++)
        if (p[from])
            return 0;
    return 1;
}

/* dest[0, dmax) was cleared on an error: only dest[0] without the
   SAFECLIB_STR_NULL_SLACK */
#ifdef SAFECLIB_STR_NULL_SLACK
#define FUZZ_CLEARED(dest, dmax) FUZZ_ASSERT(fuzz_zero(dest, 0, dmax))
#define FUZZ_WCLEARED(dest, dmax) FUZZ_ASSERT(fuzz_wzero(dest, 0, dmax))
#else
#define FUZZ_CLEARED(dest, dmax) FUZZ_ASSERT((dest)[0] == '\0')
#define FUZZ_WCLEARED(dest, dmax) FUZZ_ASSERT((dest)[0] == L'\0')
#endif

/* like fuzz_init(), and the multibyte conversions use UTF-8 */
static inline void fuzz_wchar_init(void) {
    static int done;
    fuzz_init();
    if (!done) {
        if (!setlocale(LC_ALL, "C.UTF-8") && !setlocale(LC_ALL, "C.utf8") &&
            !setlocale(LC_ALL, "en_US.UTF-8")) {
            fprintf(stderr, "no UTF-8 locale\n");
            abort();
        }
        done = 1;
    }
}
#endif

#endif /* FUZZ_WCHAR_H */
