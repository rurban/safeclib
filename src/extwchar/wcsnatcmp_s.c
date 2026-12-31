/*------------------------------------------------------------------
 * wcsnatcmp.c -- Natural order comparison of two strings
 *
 * Changed February 2018, Reini Urban
 *
 * Copyright (C) 2000, 2004 by Martin Pool <mbp sourcefrog net>
 * Copyright (C) 2018 by Reini Urban
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 *  1. The origin of this software must not be misrepresented; you must not
 *     claim that you wrote the original software. If you use this software
 *     in a product, an acknowledgment in the product documentation would be
 *     appreciated but is not required.
 *  2. Altered source versions must be plainly marked as such, and must not be
 *     misrepresented as being the original software.
 *  3. This notice may not be removed or altered from any source distribution.
 *------------------------------------------------------------------
 */

#ifdef FOR_DOXYGEN
#include "safe_str_lib.h"
#else
#include "safeclib_private.h"
#include <wctype.h>
#endif

#ifndef HAVE_ISWDIGIT
#define iswdigit(ch) isdigit((int)(ch))
#endif
#ifndef HAVE_ISWSPACE
#define iswspace(ch) isspace((int)(ch))
#endif

/**
 * @def wcsnatcmp_s(dest,dmax,src,smax,resultp)
 * @def wcsnaticmp_s(dest,dmax,src,smax,resultp)
 * @brief
 *    Natural order comparison of strings. The longest run of numbers wins
 *    over alpha chars.
 *
 * @remark EXTENSION TO
 *    ISO/IEC TR 24731, Programming languages, environments
 *    and system software interfaces, Extensions to the C Library,
 *    Part I: Bounds-checking interfaces
 *
 * @param[in]   dest       pointer to wide string to compare against
 * @param[in]   dmax       restricted maximum length of wide string dest
 * @param[in]   src        pointer to the wide string to be compared to dest
 * @param[in]   smax       restricted maximum length of wide string src
 * @param[out]  resultp    pointer to int result, greater than 0,
 *                         equal to 0 or less than 0, if the string pointed
 *                         to by dest is greater than, equal to or less
 *                         than the string pointed to by src respectively.
 *
 * @pre   Neither dest nor src shall be a null pointer.
 * @pre   resultp shall not be a null pointer.
 * @pre   dmax/smax shall not be 0
 * @pre   dmax/smax shall not be greater than RSIZE_MAX_WSTR and size of
 *        dest/src
 *
 * @return  The error code of the result. On EOK see resultp.
 * @retval  EOK        when comparison is complete. See resultp. Also when
 *                     an unterminated dest reaches dmax, equal so far, with
 *                     *resultp 0.
 * @retval  ESUNTERM   when src is unterminated within smax, and equal so far.
 *                     dest is compared up to dmax.
 * @retval  ESNULLP    when dest/src/resultp is NULL pointer
 * @retval  ESZEROL    when dmax/smax = 0
 * @retval  ESLEMAX    when dmax/smax > RSIZE_MAX_WSTR, or with
 *                     wcsnaticmp_s() a cp > 0x10ffff
 * @retval  EOVERFLOW  when dmax/smax > size of dest/src (optionally, when the
 *                     compiler knows the object_size statically)
 * @retval  ESLEWRNG   when dmax != size of dest and --enable-error-dmax
 * @retval  ENOMEM     on malloc error
 *
 * @see
 *    strnatcmp_s() wcscmp_s()
 */

/* Chars past na of a, or past nb of b, are taken as the NUL. */
static int compare_right(wchar_t const *a, size_t na, wchar_t const *b,
                         size_t nb) {
    int bias = 0;
    size_t i;

    /* The longest run of digits wins.  That aside, the greatest
       value wins, but we can't know that it will until we've scanned
       both numbers to know that they have the same magnitude, so we
       remember it in BIAS. */
    for (i = 0;; i++) {
        const wchar_t ca = i < na ? a[i] : L'\0';
        const wchar_t cb = i < nb ? b[i] : L'\0';
        if (!iswdigit((wint_t)ca) && !iswdigit((wint_t)cb))
            return bias;
        if (!iswdigit((wint_t)ca))
            return -1;
        if (!iswdigit((wint_t)cb))
            return +1;
        if (ca < cb) {
            if (!bias)
                bias = -1;
        } else if (ca > cb) {
            if (!bias)
                bias = +1;
        }
    }
}

/* Chars past na of a, or past nb of b, are taken as the NUL. */
static int compare_left(wchar_t const *a, size_t na, wchar_t const *b,
                        size_t nb) {
    size_t i;

    /* Compare two left-aligned numbers: the first to have a
       different value wins. */
    for (i = 0;; i++) {
        const wchar_t ca = i < na ? a[i] : L'\0';
        const wchar_t cb = i < nb ? b[i] : L'\0';
        if (!iswdigit((wint_t)ca) && !iswdigit((wint_t)cb))
            return 0;
        if (!iswdigit((wint_t)ca))
            return -1;
        if (!iswdigit((wint_t)cb))
            return +1;
        if (ca < cb)
            return -1;
        if (ca > cb)
            return +1;
    }
}

#ifdef FOR_DOXYGEN
errno_t wcsnatcmp_s(const wchar_t *dest, rsize_t dmax, const wchar_t *src,
                    rsize_t smax, const int fold_case, int *resultp)
#else
EXPORT errno_t _wcsnatcmp_s_chk(const wchar_t *dest, rsize_t dmax,
                                const wchar_t *src, rsize_t smax,
                                const int fold_case, int *resultp,
                                const size_t destbos, const size_t srcbos)
#endif
{
    wchar_t *d1 = NULL, *d2 = NULL;
    size_t ai, bi;
    const size_t destsz = dmax * sizeof(wchar_t);
    const size_t srcsz = smax * sizeof(wchar_t);

    CHK_SRC_NULL("wcsnatcmp_s", resultp)
    *resultp = 0;

    CHK_DEST_NULL("wcsnatcmp_s")
    CHK_SRC_NULL("wcsnatcmp_s", src)
    CHK_DMAX_ZERO("wcsnatcmp_s")
    if (unlikely(dmax == 0 || smax == 0)) {
        invoke_safe_str_constraint_handler("wcsnatcmp_s: dmax/smax is 0",
                                           (void *)dest, ESZEROL);
        return RCNEGATE(ESZEROL);
    }
    if (destbos == BOS_UNKNOWN) {
        CHK_DMAX_MAX("wcsnatcmp_s", RSIZE_MAX_WSTR)
        BND_CHK_PTR_BOUNDS(dest, destsz);
    } else {
        CHK_DESTW_OVR("wcsnatcmp_s", destsz, destbos)
    }
    if (unlikely(smax > RSIZE_MAX_WSTR)) {
        invoke_safe_str_constraint_handler("wcsnatcmp_s"
                                           ": smax exceeds max",
                                           (void *)src, ESLEMAX);
        return RCNEGATE(ESLEMAX);
    }
    if (srcbos == BOS_UNKNOWN) {
        BND_CHK_PTR_BOUNDS(src, srcsz);
    } else {
        if (unlikely(srcsz > srcbos)) {
            invoke_safe_str_constraint_handler("wcsnatcmp_s"
                                               ": smax exceeds src",
                                               (void *)src, EOVERFLOW);
            return RCNEGATE(EOVERFLOW);
        }
    }

    if (fold_case) {
        wchar_t *s1, *s2;
        rsize_t l1, l2;
        errno_t rc;

        /* wcsfc_s needs 5 spare elements per char, and expands up to 4. It
           reads src until its NUL, but dest may be unterminated within
           dmax: fold a terminated copy, placed after the result. */
        d1 = (wchar_t *)malloc((5 * dmax + 6) * sizeof(wchar_t));
        if (!d1) {
            invoke_safe_str_constraint_handler("wcsnatcmp_s"
                                               ": Cannot allocate memory",
                                               (void *)src, ENOMEM);
            return RCNEGATE(ENOMEM);
        }
        s1 = d1 + 4 * dmax + 5;
        for (l1 = 0; l1 < dmax && dest[l1]; l1++)
            s1[l1] = dest[l1];
        s1[l1] = L'\0';
        rc = wcsfc_s(d1, 4 * dmax + 5, s1, &l1);
        if (rc != EOK) {
            free(d1);
            return rc;
        }

        d2 = (wchar_t *)malloc((5 * smax + 6) * sizeof(wchar_t));
        if (!d2) {
            free(d1);
            invoke_safe_str_constraint_handler("wcsnatcmp_s"
                                               ": Cannot allocate memory",
                                               (void *)src, ENOMEM);
            return RCNEGATE(ENOMEM);
        }
        s2 = d2 + 4 * smax + 5;
        for (l2 = 0; l2 < smax && src[l2]; l2++)
            s2[l2] = src[l2];
        s2[l2] = L'\0';
        rc = wcsfc_s(d2, 4 * smax + 5, s2, &l2);
        if (rc != EOK) {
            free(d1);
            free(d2);
            return rc;
        }
        dest = d1;
        src = d2;
        dmax = l1 + 1; /* including the terminating NUL */
        smax = l2 + 1;
    }

    ai = bi = 0;
    while (ai < dmax) {
        int fractional;
        wchar_t ca = dest[ai];
        wchar_t cb = src[bi];

        /* skip over leading spaces. Only dmax chars of dest are compared,
           reaching the end of src is an error */
        while (iswspace((wint_t)ca)) {
            if (++ai >= dmax)
                goto eok;
            ca = dest[ai];
        }

        while (iswspace((wint_t)cb)) {
            if (unlikely(++bi >= smax))
                goto unterm;
            cb = src[bi];
        }

        /* process run of digits */
        if (iswdigit((wint_t)ca) && iswdigit((wint_t)cb)) {
            fractional = (ca == L'0' || cb == L'0');

            if (fractional) {
                if ((*resultp = compare_left(dest + ai, dmax - ai, src + bi,
                                             smax - bi)) != 0) {
                    goto eok;
                }
            } else if ((*resultp = compare_right(dest + ai, dmax - ai, src + bi,
                                                 smax - bi)) != 0) {
                goto eok;
            }
        }

        if (!ca && !cb) {
            /* The strings compare the same.  Perhaps the caller
               will want to call wcscmp_s to break the tie. */
            *resultp = 0;
            goto eok;
        }

        if (ca < cb) {
            *resultp = -1;
            goto eok;
        }

        if (ca > cb) {
            *resultp = 1;
            goto eok;
        }
        ++ai;
        ++bi;

        if (unlikely(bi >= smax))
            goto unterm;
    }
eok:
    if (fold_case) {
        free(d1);
        free(d2);
    }
    return RCNEGATE(EOK);

unterm:
    invoke_safe_str_constraint_handler("wcsnatcmp_s"
                                       ": src unterminated",
                                       (void *)src, ESUNTERM);
    if (fold_case) {
        free(d1);
        free(d2);
    }
    return RCNEGATE(ESUNTERM);
}

#ifdef __KERNEL__
EXPORT_SYMBOL(_wcsnatcmp_s_chk);
#endif /* __KERNEL__ */
