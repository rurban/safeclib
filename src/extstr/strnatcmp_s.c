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
 *    over alpha chars. At most dmax characters of dest are compared: if
 *    no difference is found within them, the strings compare as equal.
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
 * @retval  ESUNTERM   when src is unterminated (only when the compiler knows
 *                     the object_size of src statically). An unterminated
 *                     dest or a too small dmax is not an error.
 * @retval  ESZEROL    when dmax = 0
 * @retval  ESLEMAX    when dmax > RSIZE_MAX_STR
 * @retval  EOVERFLOW  when dmax > size of dest (optionally, when the compiler
 *                     knows the object_size statically)
 * @retval  ESLEWRNG   when dmax != size of dest and --enable-error-dmax
 *
 * @note  The characters are compared as plain chars, which are signed on
 *        most platforms. So the order of chars >= 0x80 varies by platform.
 *
 * @see
 *    strcmp_s()
 */

/* Compares the digit runs at a and b, with at most na and nb readable chars.
   Returns 0 when one of them reaches its bound, the caller then compares
   char by char up to the bounds. */
static int compare_right(char const *a, size_t na, char const *b, size_t nb) {
    int bias = 0;

    /* The longest run of digits wins.  That aside, the greatest
       value wins, but we can't know that it will until we've scanned
       both numbers to know that they have the same magnitude, so we
       remember it in BIAS. */
    for (; na && nb; a++, b++, na--, nb--) {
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
        }
    }

    return 0;
}

static int compare_left(char const *a, size_t na, char const *b, size_t nb) {
    /* Compare two left-aligned numbers: the first to have a
       different value wins. */
    for (; na && nb; a++, b++, na--, nb--) {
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
    return 0;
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

        /* skip over leading spaces. Only dmax chars of dest are compared */
        while (isspace((unsigned char)ca)) {
            if (++ai >= dmax)
                return RCNEGATE(EOK);
            ca = dest[ai];
        }

        while (isspace((unsigned char)cb)) {
            /* sentinel srcbos -1 = ULONG_MAX */
            if (unlikely(++bi >= srcbos)) {
                invoke_safe_str_constraint_handler("strnatcmp_s"
                                                   ": src unterminated",
                                                   (void *)src, ESUNTERM);
                return RCNEGATE(ESUNTERM);
            }
            cb = src[bi];
        }

        /* process run of digits */
        if (isdigit((unsigned char)ca) && isdigit((unsigned char)cb)) {
            fractional = (ca == '0' || cb == '0');

            if (fractional) {
                if ((*resultp = compare_left(dest + ai, dmax - ai, src + bi,
                                             srcbos - bi)) != 0) {
                    return RCNEGATE(EOK);
                }
            } else {
                if ((*resultp = compare_right(dest + ai, dmax - ai, src + bi,
                                              srcbos - bi)) != 0)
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
            ca = toupper((unsigned char)ca);
            cb = toupper((unsigned char)cb);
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
            invoke_safe_str_constraint_handler("strnatcmp_s"
                                               ": src unterminated",
                                               (void *)src, ESUNTERM);
            return RCNEGATE(ESUNTERM);
        }
    }
    return RCNEGATE(EOK);
}
#ifdef __KERNEL__
EXPORT_SYMBOL(_strnatcmp_s_uchk);
#endif /* __KERNEL__ */
#endif
