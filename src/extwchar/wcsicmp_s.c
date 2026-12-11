/*------------------------------------------------------------------
 * wcsicmp_s.c -- case-folded wide string compare
 *
 * October 2017, Reini Urban
 *
 * Copyright (c) 2017 by Reini Urban
 * All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following
 * conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT.  IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 *------------------------------------------------------------------
 */

#ifdef FOR_DOXYGEN
#include "safe_str_lib.h"
#else
#include "safeclib_private.h"
#endif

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

/**
 * @def wcsicmp_s(dest,dmax,src,smax,resultp)
 * @brief
 *    Compares two wide strings case-folded, via \c wcsfc_s(), i.e.
 *    case-folded and normalized, and returns if difference in the last
 * parameter. The two strings may overlap.
 *
 * @param[in]   dest       wide string to compare against
 * @param[in]   dmax       restricted maximum length of wide string dest
 * @param[in]   src        wide string to be compared to dest
 * @param[in]   smax       restricted maximum length of wide string src
 * @param[out]  resultp    pointer to result diff, greater than 0,
 *                         equal to 0 or less than 0, if the dest is greater
 *                         than, equal to or less than src respectively.
 *
 * @pre   Neither dest nor src shall be a null pointer.
 * @pre   resultp shall not be a null pointer.
 * @pre   dmax/smax shall not be 0
 * @pre   dmax/smax shall not be greater than RSIZE_MAX_WSTR and size of
 *        dest/src
 *
 * @return  The error code of the result. On EOK see resultp.
 * @retval  EOK        when comparison is complete. See resultp
 * @retval  ESNULLP    when dest/src/resultp is NULL pointer
 * @retval  ESZEROL    when dmax/smax = 0
 * @retval  ESLEMAX    when dmax/smax > RSIZE_MAX_WSTR
 * @retval  EOVERFLOW  when dmax/smax > size of dest/src (optionally, when the
 * compiler knows the object_size statically)
 * @retval  ESLEWRNG   when dmax != size of dest and --enable-error-dmax
 * @retval  ENOMEM     on malloc error
 *
 * @see
 *    strcmp_s(), wcscmp_s(), wcsncmp_s(), wcsfc_s()
 *
 */
#ifdef FOR_DOXYGEN
errno_t wcsicmp_s(const wchar_t *restrict dest, rsize_t dmax,
                  const wchar_t *restrict src, rsize_t smax, int *resultp)
#else
EXPORT errno_t _wcsicmp_s_chk(const wchar_t *restrict dest, rsize_t dmax,
                              const wchar_t *restrict src, rsize_t smax,
                              int *resultp, const size_t destbos,
                              const size_t srcbos)
#endif
{
    errno_t rc;
    wchar_t *d1, *d2;
    rsize_t l1, l2;
    const size_t destsz = dmax * sizeof(wchar_t);
    const size_t srcsz = smax * sizeof(wchar_t);

    CHK_SRC_NULL("wcsicmp_s", resultp)
    *resultp = 0;
    CHK_DEST_NULL("wcsicmp_s")
    CHK_SRC_NULL("wcsicmp_s", src)
    if (unlikely(dmax == 0 || smax == 0)) {
        invoke_safe_str_constraint_handler("wcsicmp_s: dmax/smax is 0",
                                           (void *)dest, ESZEROL);
        return RCNEGATE(ESZEROL);
    }
    if (destbos == BOS_UNKNOWN) {
        CHK_DMAX_MAX("wcsicmp_s", RSIZE_MAX_STR)
        BND_CHK_PTR_BOUNDS(dest, destsz);
    } else {
        CHK_DESTW_OVR("wcsicmp_s", destsz, destbos)
    }
    if (unlikely(smax > RSIZE_MAX_WSTR)) {
        invoke_safe_str_constraint_handler("wcsicmp_s"
                                           ": smax exceeds max",
                                           (void *)src, ESLEMAX);
        return RCNEGATE(ESLEMAX);
    }
    if (srcbos == BOS_UNKNOWN) {
        BND_CHK_PTR_BOUNDS(src, srcsz);
    } else {
        if (unlikely(srcsz > srcbos)) {
            invoke_safe_str_constraint_handler("wcsicmp_s"
                                               ": smax exceeds src",
                                               (void *)src, EOVERFLOW);
            return RCNEGATE(EOVERFLOW);
        }
    }

    /* wcsfc_s needs 5 spare elements per char, and expands up to 4.
       Behind that is room for a terminated copy of dest. */
    d1 = (wchar_t *)malloc((5 * dmax + 6) * sizeof(wchar_t));
    if (!d1) {
        invoke_safe_str_constraint_handler("wcsicmp_s"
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
        invoke_safe_str_constraint_handler("wcsicmp_s"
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

    rc = _wcscmp_s_chk(d1, l1 + 1, d2, l2 + 1, resultp,
                       (4 * dmax + 5) * sizeof(wchar_t),
                       (4 * smax + 5) * sizeof(wchar_t));
    free(d1);
    free(d2);
    return rc;
}
