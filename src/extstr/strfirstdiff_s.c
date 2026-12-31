/*------------------------------------------------------------------
 * strfirstdiff_s.c
 *
 * November 2008, Bo Berry
 *
 * Copyright (c) 2008-2011 by Cisco Systems, Inc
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

/**
 * @def strfirstdiff_s(dest,dmax,src,resultp)
 * @brief
 *    Returns the index of the first character that is different
 *    between dest and src. Index is valid only for OK.
 *    The scanning stops at the first null in dest or src, or
 *    after dmax characters. So a string which is a prefix of the
 *    other, as "ab" and "abc", has no difference.
 *
 * @remark EXTENSION TO
 *    ISO/IEC TR 24731, Programming languages, environments
 *    and system software interfaces, Extensions to the C Library,
 *    Part I: Bounds-checking interfaces
 *
 * @param[in]   dest     pointer to string to compare against
 * @param[in]   dmax     restricted maximum length of string dest
 * @param[in]   src      pointer to the string to be compared to dest
 * @param[out]  resultp  pointer to returned index to first difference
 *
 * @pre  Neither dest nor src shall be a null pointer.
 * @pre  resultp shall not be a null pointer.
 * @pre  dmax shall not be 0.
 * @pre  dmax shall not be greater than RSIZE_MAX_STR and size of dest
 *
 * @return  The error code of the result. On EOK, see resultp.
 * @retval  EOK        when index to first diff is returned in resultp
 * @retval  ESNODIFF   when no difference is found before the first null in
 *                     dest or src, or within dmax characters
 * @retval  ESNULLP    when dest, src or resultp is the NULL pointer
 * @retval  ESZEROL    when dmax = 0
 * @retval  ESLEMAX    when dmax > RSIZE_MAX_STR
 * @retval  EOVERFLOW  when dmax > size of dest (optionally, when the compiler
 *                     knows the object_size statically)
 * @retval  ESLEWRNG   when dmax != sizeof(dest) and --enable-error-dmax
 *
 * @see
 *    strfirstchar_s(), strfirstsame_s(), strlastchar_s(),
 *    strlastdiff_s(), strlastsame_s()
 *
 */
#ifdef FOR_DOXYGEN
errno_t strfirstdiff_s(const char *dest, rsize_t dmax, const char *src,
                       rsize_t *resultp)
#else
EXPORT errno_t _strfirstdiff_s_chk(const char *dest, rsize_t dmax,
                                   const char *src, rsize_t *resultp,
                                   const size_t destbos)
#endif
{
    CHK_SRC_NULL("strfirstdiff_s", resultp)
    *resultp = 0;
    CHK_DEST_NULL("strfirstdiff_s")
    CHK_SRC_NULL("strfirstdiff_s", src)
    CHK_DMAX_ZERO("strfirstdiff_s")
    if (destbos == BOS_UNKNOWN) {
        CHK_DMAX_MAX("strfirstdiff_s", RSIZE_MAX_STR)
        BND_CHK_PTR_BOUNDS(dest, dmax);
    } else {
        CHK_DEST_OVR("strfirstdiff_s", destbos)
    }

    return _strfirstdiff_s_uchk(dest, dmax, src, resultp);
}

#ifndef FOR_DOXYGEN
/* The constraints are already checked by _strfirstdiff_s_chk or proven at
   compile-time. GH #48 */
EXPORT errno_t _strfirstdiff_s_uchk(const char *dest, rsize_t dmax,
                                    const char *src, rsize_t *resultp) {
    const char *rp;

    *resultp = 0;

    /* hold reference point */
    rp = dest;

    while (dmax && *dest && *src) {

        if (*dest != *src) {
            *resultp = dest - rp;
            return (EOK);
        }
        dmax--;
        dest++;
        src++;
    }

    return (ESNODIFF);
}
#endif
