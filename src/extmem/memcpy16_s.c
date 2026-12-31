/*------------------------------------------------------------------
 * memcpy16_s
 *
 * October 2008, Bo Berry
 * October 2017, Reini Urban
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

/**
 * @def memcpy16_s(dest,dmax,src,slen)
 * @brief
 *    This function copies at most slen uint16_t's from src to dest, up to
 *    dmax bytes.
 *
 * @remark EXTENSION TO
 *    ISO/IEC JTC1 SC22 WG14 N1172, Programming languages, environments
 *    and system software interfaces, Extensions to the C Library,
 *    Part I: Bounds-checking interfaces
 *
 * @param[out] dest   pointer to the memory that will be replaced by src.
 * @param[in]  dmax   maximum length of the resulting dest, in bytes
 * @param[in]  src    pointer to the memory that will be copied to dest
 * @param[in]  slen   number of uint16_t's to be copied
 *
 * @pre   Neither dest nor src shall be a null pointer.
 * @pre   dmax shall not be 0.
 * @pre   dmax shall not be greater than RSIZE_MAX_MEM and sizeof(dest)
 * @pre   2*slen shall not be greater than RSIZE_MAX_MEM and sizeof(src)
 * @pre   2*slen shall not be greater than dmax.
 * @pre   Copying shall not take place between regions that overlap.
 *
 * @note  The overlap is checked in whole uint16_t's, dmax/2. A src starting
 *        at the trailing odd byte of dmax is not detected as overlap, as the
 *        copy never reaches it. dest == src is allowed.
 *
 * @return  If there is a runtime-constraint violation, memcpy16_s
 *          stores zeros in the first dmax bytes of the region pointed to
 *          by dest if dest and dmax are valid.
 * @retval  EOK         when operation is successful or slen = 0
 * @retval  ESNULLP     when dest/src is NULL POINTER
 * @retval  ESZEROL     when dmax = ZERO
 * @retval  ESLEMAX     when dmax > RSIZE_MAX_MEM or slen > RSIZE_MAX_MEM16
 * @retval  EOVERFLOW   when dmax > size of dest (optionally, when the compiler
 *                      knows the object_size statically).
 *                      Or when 2*slen > size of src (optionally, when the
 *                      compiler knows the object_size statically)
 * @retval  ESLEWRNG    when dmax != sizeof(dest) and --enable-error-dmax
 * @retval  ESNOSPC     when 2*slen > dmax
 * @retval  ESOVRLP     when src memory overlaps dest
 *
 * @see
 *    wmemcpy_s(), memcpy_s(), memcpy32_s(), wmemmove_s(), memmove16_s()
 *
 */
#ifdef FOR_DOXYGEN
errno_t memcpy16_s(uint16_t *dest, rsize_t dmax, const uint16_t *src,
                   rsize_t slen)
#else
EXPORT errno_t _memcpy16_s_chk(uint16_t *dest, rsize_t dmax,
                               const uint16_t *src, rsize_t slen,
                               const size_t destbos, const size_t srcbos)
#endif
{
    size_t smax; /* in bytes */

    if (unlikely(slen == 0)) { /* Since C11 slen=0 is allowed */
        return EOK;
    }
    CHK_DEST_MEM_NULL("memcpy16_s")
    CHK_DMAX_MEM_ZERO("memcpy16_s")
    if (destbos == BOS_UNKNOWN) {
        CHK_DMAX_MEM_MAX("memcpy16_s", RSIZE_MAX_MEM)
        BND_CHK_PTR_BOUNDS(dest, dmax);
    } else {
        CHK_DEST_MEM_OVR("memcpy16_s", destbos)
        /* Note: like memcpy_s, we don't set dmax to destbos. It is only an
           upper bound with a variable offset, and would fake an overlap. */
    }
    CHK_SRC_MEM_NULL_CLEAR("memcpy16_s", src)
    /* check the element count, slen * 2 may wrap */
    if (unlikely(slen > dmax / 2)) {
        errno_t error = slen > RSIZE_MAX_MEM16 ? ESLEMAX : ESNOSPC;
        handle_mem_error((void *)dest, dmax, "memcpy16_s: slen exceeds max",
                         error);
        return RCNEGATE(error);
    }
    smax = slen * 2;

    if (srcbos == BOS_UNKNOWN) {
        BND_CHK_PTR_BOUNDS(src, smax);
    } else {
        if (unlikely(smax > srcbos)) {
            handle_mem_error(dest, dmax, "memcpy16_s: slen exceeds src",
                             EOVERFLOW);
            return (RCNEGATE(EOVERFLOW));
        }
    }

    /* overlap is disallowed, but allow dest==src */
    if (unlikely(CHK_OVRLP_BUTSAME(dest, dmax / 2, src, slen))) {
        mem_prim_set(dest, dmax, 0);
        MEMORY_BARRIER;
        invoke_safe_mem_constraint_handler("memcpy16_s: overlap undefined",
                                           (void *)dest, ESOVRLP);
        return (RCNEGATE(ESOVRLP));
    }

    /*
     * now perform the copy
     */
    mem_prim_move16(dest, src, slen);

    return (RCNEGATE(EOK));
}

#ifndef FOR_DOXYGEN
/* All other constraints are already proven at compile-time. GH #48 */
EXPORT errno_t _memcpy16_s_uchk(uint16_t *dest, rsize_t dmax,
                                const uint16_t *src, rsize_t slen) {
    /* overlap is disallowed, but allow dest==src */
    if (unlikely(CHK_OVRLP_BUTSAME(dest, dmax / 2, src, slen))) {
        mem_prim_set(dest, dmax, 0);
        MEMORY_BARRIER;
        invoke_safe_mem_constraint_handler("memcpy16_s: overlap undefined",
                                           (void *)dest, ESOVRLP);
        return (RCNEGATE(ESOVRLP));
    }
    mem_prim_move16(dest, src, slen);
    return (RCNEGATE(EOK));
}
#endif
