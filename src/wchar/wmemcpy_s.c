/*------------------------------------------------------------------
 * wmemcpy_s
 *
 * October 2008, Bo Berry
 * September 2017, Reini Urban
 * January 2018, Reini Urban
 *
 * Copyright (c) 2008-2011 Cisco Systems
 * Copyright (c) 2017,2018 Reini Urban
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
#include "mem/mem_primitives_lib.h"
#endif

#ifdef HAVE_WCHAR_H

#if SIZEOF_WCHAR_T == 2
#define wmem_type uint16_t
#define wmem_set mem_prim_set16
#define wmem_move mem_prim_move16
#elif SIZEOF_WCHAR_T == 4
#define wmem_type uint32_t
#define wmem_set mem_prim_set32
#define wmem_move mem_prim_move32
#else
#error sizeof(wchar_t)?
#endif

#if defined(TEST_MSVCRT) && defined(HAVE_WMEMCPY_S)
#else

/**
 * @def wmemcpy_s(dest,dlen,src,count)
 * @brief
 *    This function copies at most count wchar_t's from src to dest, up to
 *    dlen. If count is zero, the function does nothing.
 *
 * @remark EXTENSION TO
 *    * C11 standard (ISO/IEC 9899:2011):
 *    K.3.9.2.1.3 The wmemcpy_s function (p: 641)
 *    http://en.cppreference.com/w/c/string/wide/wmemcpy
 *    * ISO/IEC JTC1 SC22 WG14 N1172, Programming languages, environments
 *    and system software interfaces, Extensions to the C Library,
 *    Part I: Bounds-checking interfaces
 *
 * @param[out] dest   pointer to the wide string that will be replaced by src.
 * @param[in]  dlen   maximum length of the resulting dest, in wchar_t
 * @param[in]  src    pointer to the wide string that will be copied to dest
 * @param[in]  count  number of wide characters to copy
 *
 * @pre   Neither dest nor src shall be a null pointer.
 * @pre   dlen shall not be 0.
 * @pre   dlen shall not be greater than RSIZE_MAX_WMEM and the size of dest
 * @pre   count shall not be greater than dlen and the size of src
 * @pre   Copying shall not take place between regions that overlap.
 *
 * @return  If there is a runtime-constraint violation, the memcpy_s function
 *          stores zeros in the first dlen bytes of the region pointed to
 *          by dest if dest is not a null pointer and count is valid.
 * @retval  EOK         when operation is successful
 * @retval  ESNULLP     when dest or src is a NULL POINTER
 * @retval  ESZEROL     when dlen = ZERO
 * @retval  ESLEMAX     when dlen/count > RSIZE_MAX_WMEM
 * @retval  EOVERFLOW   when dlen/count > size of dest/src (optionally, when
 * the compiler knows the object_size statically)
 * @retval  ESLEWRNG    when dlen != sizeof(dest) and --enable-error-dmax
 * @retval  ESNOSPC     when dlen < count
 * @retval  ESOVRLP     when src memory overlaps dst
 *
 * @see
 *    memcpy_s(), memcpy16_s(), wmemmove_s(), memmove16_s()
 *
 */
#ifdef FOR_DOXYGEN
errno_t wmemcpy_s(wchar_t *dest, rsize_t dlen, const wchar_t *src,
                  rsize_t count)
#else
EXPORT errno_t _wmemcpy_s_chk(wchar_t *dest, rsize_t dlen, const wchar_t *src,
                              rsize_t count, const size_t destbos,
                              const size_t srcbos)
#endif
{
    rsize_t dmax;
    rsize_t smax;

    if (unlikely(count == 0)) {
        return (RCNEGATE(EOK));
    }

    CHK_DEST_MEM_NULL("wmemcpy_s")
    /* in wchar_t's, before dlen * sizeof(wchar_t) can wrap */
    if (unlikely(dlen > RSIZE_MAX_WMEM)) {
        invoke_safe_mem_constraint_handler("wmemcpy_s: dlen exceeds max",
                                           (void *)dest, ESLEMAX);
        return (RCNEGATE(ESLEMAX));
    }
    dmax = dlen * SIZEOF_WCHAR_T;
    CHK_DMAX_MEM_ZERO("wmemcpy_s")
    if (destbos == BOS_UNKNOWN) {
        BND_CHK_PTR_BOUNDS(dest, dmax);
    } else {
        CHK_DEST_MEM_OVR("wmemcpy_s", destbos)
    }
    CHK_SRC_MEM_NULL_CLEAR("wmemcpy_s", src)
    /* and before count * sizeof(wchar_t) can wrap */
    if (unlikely(count > dlen)) {
        errno_t error = count > RSIZE_MAX_WMEM ? ESLEMAX : ESNOSPC;
        handle_mem_error((void *)dest, dmax, "wmemcpy_s: count exceeds max",
                         error);
        return (RCNEGATE(error));
    }
    smax = count * SIZEOF_WCHAR_T;

    if (srcbos == BOS_UNKNOWN) {
        BND_CHK_PTR_BOUNDS(src, smax);
    } else {
        if (unlikely(smax > srcbos)) {
            wmem_set((wmem_type *)dest, (uint32_t)dlen, 0);
            MEMORY_BARRIER;
            invoke_safe_mem_constraint_handler("wmemcpy_s: slen exceeds src",
                                               (void *)src, EOVERFLOW);
            return (RCNEGATE(EOVERFLOW));
        }
    }

    /* overlap is disallowed, but allow dest==src */
    if (unlikely(CHK_OVRLP_BUTSAME(dest, dlen, src, count))) {
        wmem_set((wmem_type *)dest, (uint32_t)dlen, 0);
        MEMORY_BARRIER;
        invoke_safe_mem_constraint_handler("wmemcpy_s: overlap undefined",
                                           (void *)dest, ESOVRLP);
        return (RCNEGATE(ESOVRLP));
    }

    /*
     * now perform the copy
     */
    wmem_move((wmem_type *)dest, (wmem_type *)src, (uint32_t)count);

    return (RCNEGATE(EOK));
}

#ifndef FOR_DOXYGEN
/* All other constraints are already proven at compile-time. GH #48 */
EXPORT errno_t _wmemcpy_s_uchk(wchar_t *restrict dest, rsize_t dlen,
                               const wchar_t *restrict src, rsize_t count) {
    /* overlap is disallowed, but allow dest==src */
    if (unlikely(CHK_OVRLP_BUTSAME(dest, dlen, src, count))) {
        wmem_set((wmem_type *)dest, (uint32_t)dlen, 0);
        MEMORY_BARRIER;
        invoke_safe_mem_constraint_handler("wmemcpy_s: overlap undefined",
                                           (void *)dest, ESOVRLP);
        return (RCNEGATE(ESOVRLP));
    }
    wmem_move((wmem_type *)dest, (wmem_type *)src, (uint32_t)count);
    return (RCNEGATE(EOK));
}
#endif

#endif /* TEST_MSVCRT */
#endif /* HAVE_WCHAR_H */
