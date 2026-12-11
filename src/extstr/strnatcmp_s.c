/*------------------------------------------------------------------
 * strnatcmp.c -- Natural order comparison of two strings
 *
 * Changed February 2018, Reini Urban
 *
 * Copyright (C) 2000, 2004 by Martin Pool <mbp sourcefrog net>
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
#endif

/**
 * @def strnatcmp_s(dest,dmax,src,resultp)
 * @brief
 *    Natural order comparison of strings. The longest run of numbers wins
 *    over alpha chars.
 *
 * @remark EXTENSION TO
 *    ISO/IEC TR 24731, Programming languages, environments
 *    and system software interfaces, Extensions to the C Library,
 *    Part I: Bounds-checking interfaces
 *
 * @param[in]   dest       pointer to string to compare against
 * @param[in]   dmax       restricted maximum length of string dest
 * @param[in]   src        pointer to the string to be compared to dest
 * @param[out]  resultp    pointer to int result, greater than 0,
 *                         equal to 0 or less than 0, if the string pointed
 *                         to by dest is greater than, equal to or less
 *                         than the string pointed to by src respectively.
 *
 * @pre   Neither dest nor src shall be a null pointer.
 * @pre   resultp shall not be a null pointer.
 * @pre   dmax shall not be 0
 * @pre   dmax shall not be greater than RSIZE_MAX_STR or size of dest
 *
 * @return  The error code of the result. On EOK, see resultp.
 * @retval  EOK        when comparison is complete and the result is returned
 *                     in resultp
 * @retval  ESNULLP    when dest, src or resultp is the NULL pointer
 * @retval  ESUNTERM   when dest or src is unterminated, or dmax is too small.
 * @retval  ESZEROL    when dmax = 0
 * @retval  ESLEMAX    when dmax > RSIZE_MAX_STR
 * @retval  EOVERFLOW  when dmax > size of dest (optionally, when the compiler
 *                     knows the object_size statically)
 * @retval  ESLEWRNG   when dmax != size of dest and --enable-error-dmax
 *
 * @see
 *    strcmp_s()
 */

/* result of compare_left/compare_right when max was reached within the
   digit run, i.e. one of the strings is not terminated within its bound */
#define NAT_UNTERM 2

/* max: the remaining length of the shorter of a and b */
static int compare_right(char const *a, char const *b, size_t max) {
    int bias = 0;

    /* The longest run of digits wins.  That aside, the greatest
       value wins, but we can't know that it will until we've scanned
       both numbers to know that they have the same magnitude, so we
       remember it in BIAS. */
    for (; max; a++, b++, max--) {
        if (!isdigit((unsigned char)*a) && !isdigit((unsigned char)*b))
            return bias;
        if (!isdigit((unsigned char)*a))
            return -1;
        if (!isdigit((unsigned char)*b))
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
static int compare_left(char const *a, char const *b, size_t max) {
    /* Compare two left-aligned numbers: the first to have a
       different value wins. */
    for (; max; a++, b++, max--) {
        if (!isdigit((unsigned char)*a) && !isdigit((unsigned char)*b))
            return 0;
        if (!isdigit((unsigned char)*a))
            return -1;
        if (!isdigit((unsigned char)*b))
            return +1;
        if (*a < *b)
            return -1;
        if (*a > *b)
            return +1;
    }
    return NAT_UNTERM;
}

#ifdef FOR_DOXYGEN
errno_t strnatcmp_s(const char *dest, rsize_t dmax, const char *src,
                    const int fold_case, int *resultp)
#else
EXPORT errno_t _strnatcmp_s_chk(const char *dest, rsize_t dmax, const char *src,
                                const int fold_case, int *resultp,
                                const size_t destbos, const size_t srcbos)
#endif
{
    CHK_SRC_NULL("strnatcmp_s", resultp)
    *resultp = 0;

    CHK_DEST_NULL("strnatcmp_s")
    CHK_SRC_NULL("strnatcmp_s", src)
    CHK_DMAX_ZERO("strnatcmp_s")
    if (destbos == BOS_UNKNOWN) {
        CHK_DMAX_MAX("strnatcmp_s", RSIZE_MAX_STR)
        BND_CHK_PTR_BOUNDS(dest, dmax);
    } else {
        CHK_DEST_OVR("strnatcmp_s", destbos)
    }

    return _strnatcmp_s_uchk(dest, dmax, src, fold_case, resultp, srcbos);
}
#ifdef __KERNEL__
EXPORT_SYMBOL(_strnatcmp_s_chk);
#endif /* __KERNEL__ */

#ifndef FOR_DOXYGEN
/* The constraints are already checked by _strnatcmp_s_chk or proven at
   compile-time. GH #48 */
EXPORT errno_t _strnatcmp_s_uchk(const char *dest, rsize_t dmax,
                                 const char *src, const int fold_case,
                                 int *resultp, const size_t srcbos) {
    size_t ai, bi;
    char ca, cb;
    int fractional;

    *resultp = 0;
    ai = bi = 0;
    while (ai < dmax) {
        ca = dest[ai];
        cb = src[bi];

        /* skip over leading spaces or zeros */
        while (isspace((unsigned char)ca)) {
            if (unlikely(++ai >= dmax)) {
                goto dest_unterm;
            }
            ca = dest[ai];
        }

        while (isspace((unsigned char)cb)) {
            if (unlikely(++bi >= srcbos)) {
                goto src_unterm;
            }
            cb = src[bi];
        }

        /* process run of digits */
        if (isdigit((unsigned char)ca) && isdigit((unsigned char)cb)) {
            const size_t amax = dmax - ai;
            const size_t bmax = srcbos - bi;
            const size_t max = amax < bmax ? amax : bmax;
            int result;

            fractional = (ca == '0' || cb == '0');

            if (fractional) {
                result = compare_left(dest + ai, src + bi, max);
            } else {
                result = compare_right(dest + ai, src + bi, max);
            }
            if (unlikely(result == NAT_UNTERM)) {
                if (amax <= bmax) {
                    goto dest_unterm;
                }
                goto src_unterm;
            }
            if (result != 0) {
                *resultp = result;
                return RCNEGATE(EOK);
            }
        }

        if (!ca && !cb) {
            /* The strings compare the same.  Perhaps the caller
               will want to call strcmp_s to break the tie. */
            *resultp = 0;
            return RCNEGATE(EOK);
        }

        if (fold_case) {
            ca = (char)toupper((unsigned char)ca);
            cb = (char)toupper((unsigned char)cb);
        }

        if (ca < cb) {
            *resultp = -1;
            return RCNEGATE(EOK);
        }

        if (ca > cb) {
            *resultp = 1;
            return RCNEGATE(EOK);
        }
        ++ai;
        ++bi;

        /* sentinel srcbos -1 = ULONG_MAX */
        if (unlikely(bi >= srcbos)) {
            goto src_unterm;
        }
    }

dest_unterm:
    invoke_safe_str_constraint_handler("strnatcmp_s"
                                       ": dest unterminated",
                                       (void *)dest, ESUNTERM);
    return RCNEGATE(ESUNTERM);

src_unterm:
    invoke_safe_str_constraint_handler("strnatcmp_s"
                                       ": src unterminated",
                                       (void *)src, ESUNTERM);
    return RCNEGATE(ESUNTERM);
}
#ifdef __KERNEL__
EXPORT_SYMBOL(_strnatcmp_s_uchk);
#endif /* __KERNEL__ */
#endif
