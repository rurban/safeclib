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
 * @retval  EOK        when comparison is complete. See resultp
 * @retval  ESUNTERM   when dest or src is unterminated, or dmax is too small.
 * @retval  ESNULLP    when dest/src/resultp is NULL pointer
 * @retval  ESZEROL    when dmax/smax = 0
 * @retval  ESLEMAX    when dmax/smax > RSIZE_MAX_WSTR
 * @retval  EOVERFLOW  when dmax/smax > size of dest/src (optionally, when the
 *                     compiler knows the object_size statically)
 * @retval  ESLEWRNG   when dmax != size of dest and --enable-error-dmax
 * @retval  ENOMEM     on malloc error
 *
 * @see
 *    strnatcmp_s() wcscmp_s()
 */

/* result of compare_left/compare_right when max was reached within the
   digit run, i.e. one of the strings is not terminated within its bound */
#define NAT_UNTERM 2

/* max: the remaining length of the shorter of a and b */
static int compare_right(wchar_t const *a, wchar_t const *b, size_t max) {
    int bias = 0;

    /* The longest run of digits wins.  That aside, the greatest
       value wins, but we can't know that it will until we've scanned
       both numbers to know that they have the same magnitude, so we
       remember it in BIAS. */
    for (; max; a++, b++, max--) {
        if (!iswdigit((wint_t)*a) && !iswdigit((wint_t)*b))
            return bias;
        if (!iswdigit((wint_t)*a))
            return -1;
        if (!iswdigit((wint_t)*b))
            return +1;
        if (*a < *b) {
            if (!bias)
                bias = -1;
        } else if (*a > *b) {
            if (!bias)
                bias = +1;
        } else if (!*a && !*b)
            return bias;
    }

    return NAT_UNTERM;
}

/* max: the remaining length of the shorter of a and b */
static int compare_left(wchar_t const *a, wchar_t const *b, size_t max) {
    /* Compare two left-aligned numbers: the first to have a
       different value wins. */
    for (; max; a++, b++, max--) {
        if (!iswdigit((wint_t)*a) && !iswdigit((wint_t)*b))
            return 0;
        if (!iswdigit((wint_t)*a))
            return -1;
        if (!iswdigit((wint_t)*b))
            return +1;
        if (*a < *b)
            return -1;
        if (*a > *b)
            return +1;
    }
    return NAT_UNTERM;
}

/* wcsfc_s only stops at the NUL. Returns str if it is terminated within max,
   else a terminated copy of its first max chars in buf. */
static const wchar_t *_wcs_bounded(const wchar_t *str, rsize_t max,
                                   wchar_t *buf) {
    rsize_t i;

    for (i = 0; i < max; i++) {
        if (!str[i])
            return str;
    }
    memcpy(buf, str, max * sizeof(wchar_t));
    buf[max] = L'\0';
    return buf;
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
    CHK_DMAX_MAX("wcsnatcmp_s", RSIZE_MAX_WSTR)
    if (destbos == BOS_UNKNOWN) {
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
        rsize_t l1, l2;
        errno_t rc;

        /* wcsfc_s needs 5 spare elements per char, and expands up to 4.
           Behind that is room for a terminated copy of dest. */
        d1 = (wchar_t *)malloc((5 * dmax + 6) * sizeof(wchar_t));
        if (!d1) {
            invoke_safe_str_constraint_handler("wcsnatcmp_s"
                                               ": Cannot allocate memory",
                                               (void *)src, ENOMEM);
            return RCNEGATE(ENOMEM);
        }
        rc = _wcsfc_s_chk(d1, 4 * dmax + 5,
                          _wcs_bounded(dest, dmax, d1 + 4 * dmax + 5), &l1,
                          BOS_UNKNOWN);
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
        rc = _wcsfc_s_chk(d2, 4 * smax + 5,
                          _wcs_bounded(src, smax, d2 + 4 * smax + 5), &l2,
                          BOS_UNKNOWN);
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

        /* skip over leading spaces or zeros */
        while (iswspace((wint_t)ca)) {
            if (unlikely(++ai >= dmax))
                goto dest_unterm;
            ca = dest[ai];
        }

        while (iswspace((wint_t)cb)) {
            if (unlikely(++bi >= smax))
                goto src_unterm;
            cb = src[bi];
        }

        /* process run of digits */
        if (iswdigit((wint_t)ca) && iswdigit((wint_t)cb)) {
            const size_t amax = dmax - ai;
            const size_t bmax = smax - bi;
            const size_t max = amax < bmax ? amax : bmax;
            int result;

            fractional = (ca == L'0' || cb == L'0');

            if (fractional) {
                result = compare_left(dest + ai, src + bi, max);
            } else {
                result = compare_right(dest + ai, src + bi, max);
            }
            if (unlikely(result == NAT_UNTERM)) {
                if (amax <= bmax)
                    goto dest_unterm;
                goto src_unterm;
            }
            if (result != 0) {
                *resultp = result;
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
            goto src_unterm;
    }
    /* dest is not terminated within dmax */
    goto dest_unterm;

eok:
    if (fold_case) {
        free(d1);
        free(d2);
    }
    return RCNEGATE(EOK);

dest_unterm:
    invoke_safe_str_constraint_handler("wcsnatcmp_s"
                                       ": dest unterminated",
                                       (void *)dest, ESUNTERM);
    if (fold_case) {
        free(d1);
        free(d2);
    }
    return RCNEGATE(ESUNTERM);

src_unterm:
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
