/*------------------------------------------------------------------
 * memset16_s
 *
 * October 2008, Bo Berry
 * Copyright (c) 2017 Reini Urban
 *
 * Copyright (c) 2008-2011 Cisco Systems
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
 * @def memset16_s(dest,dmax,value,n)
 * @brief
 *    Sets the first n uint16_t values starting at dest to the specified value,
 *    but maximal dmax/2 values.
 *
 * @remark EXTENSION TO
 *    ISO/IEC JTC1 SC22 WG14 N1172, Programming languages, environments
 *    and system software interfaces, Extensions to the C Library,
 *    Part I: Bounds-checking interfaces
 *
 * @param[out]  dest   pointer to memory that will be set to the value
 * @param[in]   dmax   maximum number of bytes to be written
 * @param[in]   value  byte value to be written
 * @param[in]   n      number of short (2-byte) words to be set
 *
 * @pre  dest shall not be a null pointer.
 * @pre  dmax shall not be greater than RSIZE_MAX_MEM or size of dest.
 * @pre  n shall not be greater than RSIZE_MAX_MEM16.
 * @pre  2*n may not be greater than dmax
 *
 * @return  If there is a runtime-constraints violation, and if dest is
 *          not a null pointer, and if dmax is not larger than
 *          RSIZE_MAX_MEM, then, before reporting the
 *          runtime-constraints violation, memset16_s() sets dmax/2
 *          whole uint16_t values in the destination. A trailing odd
 *          byte of dmax is left unchanged.
 * @retval  EOK         when operation is successful or n = 0
 * @retval  ESNULLP     when dest is NULL POINTER
 * @retval  ESLEMAX     when dmax > RSIZE_MAX_MEM or n > RSIZE_MAX_MEM16
 * @retval  EOVERFLOW   when dmax > size of dest (optionally, when the compiler
 *                      knows the object_size statically)
 * @retval  ESLEWRNG    when dmax != size of dest and --enable-error-dmax
 * @retval  ESNOSPC     when 2*n > dmax, also with dmax = 0. There is no
 *                      ESZEROL.
 *
 * @see
 *    memset_s(), memset32_s()
 *
 */
#ifdef FOR_DOXYGEN
errno_t memset16_s(uint16_t *dest, rsize_t dmax, uint16_t value, rsize_t n)
#else
EXPORT errno_t _memset16_s_chk(uint16_t *dest, rsize_t dmax, uint16_t value,
                               rsize_t n, const size_t destbos)
#endif
{
    errno_t err;

    CHK_DEST_MEM_NULL("memset16_s")
    if (unlikely(n == 0)) { /* Since C11 n=0 is allowed */
        return EOK;
    }
    if (destbos == BOS_UNKNOWN) {
        CHK_DMAX_MEM_MAX("memset16_s", RSIZE_MAX_MEM)
        BND_CHK_PTR_BOUNDS(dest, n);
    } else {
        CHK_DEST_MEM_OVR("memset16_s", destbos)
    }

    err = EOK;

    if (unlikely(n > dmax / 2)) {
        err = n > RSIZE_MAX_MEM16 ? ESLEMAX : ESNOSPC;
        n = dmax / 2;
    }

    mem_prim_set16(dest, n, value);
    MEMORY_BARRIER;

    /* report the violation only after dest was set */
    if (unlikely(err != EOK)) {
        invoke_safe_mem_constraint_handler("memset16_s: n exceeds dmax", dest,
                                           err);
    }

    return (RCNEGATE(err));
}

#ifndef FOR_DOXYGEN
/* All constraints are already proven at compile-time. GH #48 */
EXPORT errno_t _memset16_s_uchk(uint16_t *dest, uint16_t value, rsize_t n) {
    mem_prim_set16(dest, n, value);
    MEMORY_BARRIER;
    return (RCNEGATE(EOK));
}
#endif
