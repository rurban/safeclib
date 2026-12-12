/*------------------------------------------------------------------
 * memrchr_s.c
 *
 * September 2017, Reini Urban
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
#include "safe_mem_lib.h"
#else
#include "safeclib_private.h"
#endif

#ifdef HAVE_MEMRCHR
#ifndef _ISOC11_SOURCE
extern void *memrchr(const void *, int, size_t);
#endif
#endif

/**
 * @def memrchr_s(dest,dmax,ch,result)
 * @brief
 *    Finds the last occurrence of ch (after conversion to char as if by
 *    (char)ch) in the null-terminated byte string pointed to by dest (each
 *    character interpreted as unsigned char). The terminating NUL character
 *    is considered to be a part of the string and can be found when searching
 *    for '\0'.
 *
 * @remark IMPLEMENTED IN
 *
 * @param[in]  dest    pointer to string buffer to compare against
 * @param[in]  dmax    restricted maximum length of dest
 * @param[in]  ch      character to search for
 * @param[out] resultp pointer to char* in dest on EOK
 *
 * @pre  Neither dest nor result shall be a null pointer.
 * @pre  dmax shall not be 0.
 * @pre  dmax shall not be greater than RSIZE_MAX_MEM and size of dest
 * @pre  ch shall not be greater than 255
 *
 * @return  The error code of the result. On EOK, see resultp.
 * @retval  EOK        when the character was successfully found. See resultp
 * @retval  ESNOTFND   when ch not found in dest
 * @retval  ESNULLP    when dest or resultp is a NULL pointer
 * @retval  ESZEROL    when dmax = 0
 * @retval  ESLEMAX    when dmax > RSIZE_MAX_MEM or ch > 255
 * @retval  EOVERFLOW  when dmax > size of dest (optionally, when the compiler
 *                     knows the object_size statically)
 * @retval  ESLEWRNG   when dmax != size of dest and --enable-error-dmax
 *
 * @see
 *    memrchr_s(), strchr_s(), memchr_s(), strspn_s(), strstr_s()
 *
 */
#ifdef FOR_DOXYGEN
errno_t memrchr_s(const void *restrict dest, rsize_t dmax, const int ch,
                  void **resultp)
#else
EXPORT errno_t _memrchr_s_chk(const void *restrict dest, rsize_t dmax,
                              const int ch, void **resultp,
                              const size_t destbos)
#endif
{
    if (unlikely(resultp == NULL)) {
        invoke_safe_mem_constraint_handler("memrchr_s: resultp is null", NULL,
                                           ESNULLP);
        return RCNEGATE(ESNULLP);
    }
    *resultp = NULL;

    CHK_DEST_MEM_NULL("memrchr_s")
    CHK_DMAX_MEM_ZERO("memrchr_s")
    if (destbos == BOS_UNKNOWN) {
        CHK_DMAX_MEM_MAX("memrchr_s", RSIZE_MAX_MEM)
        BND_CHK_PTR_BOUNDS(dest, dmax);
    } else {
        CHK_DEST_MEM_OVR("memrchr_s", destbos)
    }
    if (unlikely(ch > 255)) {
        invoke_safe_mem_constraint_handler("memrchr_s: ch exceeds max", NULL,
                                           ESLEMAX);
        return RCNEGATE(ESLEMAX);
    }

    return _memrchr_s_uchk(dest, dmax, ch, resultp);
}

#ifndef FOR_DOXYGEN
/* The constraints are already checked by _memrchr_s_chk or proven at
   compile-time. GH #48 */
EXPORT errno_t _memrchr_s_uchk(const void *dest, rsize_t dmax, const int ch,
                               void **resultp) {
/* newlib 4.6 memrchr does misaligned word loads (bus error on Cortex-M0),
   fixed with newlib commit 4f9fa1ec3 */
#if defined(HAVE_MEMRCHR) &&                                                   \
    !(defined(__NEWLIB__) && __NEWLIB__ == 4 && __NEWLIB_MINOR__ == 6)
    /* compares wordwise */
    *resultp = (void *)memrchr((const void *)dest, ch, (size_t)dmax);

    if (!*resultp)
        return RCNEGATE(ESNOTFND);
    return RCNEGATE(EOK);
#else
    *resultp = NULL;
    {
        const uint8_t *s = (uint8_t *)dest;
        uint8_t u8 = (uint8_t)ch;
        while (dmax--) {
            if (s[dmax] == u8) {
                *resultp = (void *)&s[dmax];
                return RCNEGATE(EOK);
            }
        }
    }
    return RCNEGATE(ESNOTFND);
#endif
}
#endif
