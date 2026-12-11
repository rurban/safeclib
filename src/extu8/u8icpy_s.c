/*------------------------------------------------------------------
 * u8icpy_s.c
 *
 * September 2020, Reini Urban (WIP)
 *
 * Copyright (c) 2017,2020 by Reini Urban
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
#include "safe_u8_lib.h"
#else
#include "safeclib_private.h"
#include "u8_private.h"
#endif

/**
 * @def u8icpy_s(dest,dmax,src)
 * @brief
 *    The \c u8icpy_s function validates the utf-8 string pointed to by
 *    \c src, normalizes it to NFC and stores the result into the buffer
 *    pointed to by dest. So identifier strings (\c char8i_t) can be compared
 *    with \c u8icmp_s() or searched with \c u8iu8i_s() and \c u8ifcu8_s()
 *    without normalizing them again.
 *    dest may be the same pointer as src, to normalize in-place.
 *    The mixed scripts and bidi restrictions for identifiers (TR36, TR39)
 *    are not checked yet.
 *    With \c SAFECLIB_STR_NULL_SLACK defined all elements following the
 *    terminating null character (if any) written by \c u8icpy_s in the
 *    array of \c dmax characters pointed to by \c dest are nulled when
 *    \c u8icpy_s returns.
 *
 * @param[out]  dest  pointer to utf-8 string that will be replaced by the
 *                    normalized src.
 * @param[in]   dmax  restricted maximum length of dest
 * @param[in]   src   pointer to the utf-8 string that will be normalized and
 *                    copied to dest
 *
 * @pre Neither dest nor src shall be a null pointer.
 * @pre dmax shall not be greater than RSIZE_MAX_STR and size of dest.
 * @pre dmax shall not equal zero.
 * @pre dmax shall be greater than the byte-length of the normalized src.
 * @pre src shall be shorter than RSIZE_MAX_STR.
 * @pre Copying shall not take place between objects that overlap, unless
 *      dest and src are the same.
 *
 * @note C11 uses RSIZE_MAX, not RSIZE_MAX_STR.
 *
 * @return  If there is a runtime-constraint violation, then if dest
 *          is not a null pointer and dmax is greater than zero and
 *          not greater than RSIZE_MAX_STR, then u8icpy_s nulls dest.
 * @retval  EOK         when successful operation, the normalized utf-8
 *                      characters in src were copied into dest and the result
 *                      is null terminated.
 * @retval  ESNULLP     when dest or src is a NULL pointer
 * @retval  ESZEROL     when dmax = 0
 * @retval  ESLEMAX     when dmax > RSIZE_MAX_STR
 * @retval  EOVERFLOW   when dmax > size of dest (optionally, when the compiler
 *                      knows the object_size statically)
 * @retval  ESLEWRNG    when dmax != size of dest and --enable-error-dmax
 * @retval  ESOVRLP     when buffers overlap
 * @retval  ESNOSPC     when the normalized src does not fit into dest, or
 *                      src is not shorter than RSIZE_MAX_STR
 * @retval  EILSEQ      when src contains an illegal or truncated UTF-8
 *                      sequence
 * @retval  ENOMEM      when the normalization scratch buffer could not be
 *                      allocated
 * @retval  *           any error returned by u8norm_s() while normalizing
 *
 * @see
 *    u8cpy_s(), u8icat_s(), u8icmp_s(), u8norm_s()
 */
#ifdef FOR_DOXYGEN
errno_t u8icpy_s(char8i_t *restrict dest, rsize_t dmax,
                 const char8_t *restrict src)
#else
EXPORT errno_t _u8icpy_s_chk(char8i_t *restrict dest, rsize_t dmax,
                             const char8_t *restrict src, const size_t destbos)
#endif
{
    char8_t stackbuf[128];
    char8_t *buf = stackbuf;
    rsize_t slen, cap, len;
    errno_t rc;

    CHK_DEST_NULL("u8icpy_s")
    CHK_DMAX_ZERO("u8icpy_s")
    if (destbos == BOS_UNKNOWN) {
        CHK_DMAX_MAX("u8icpy_s", RSIZE_MAX_STR)
        BND_CHK_PTR_BOUNDS(dest, dmax);
    } else {
        CHK_DEST_OVR_CLEAR("u8icpy_s", destbos)
    }
    CHK_SRC_NULL_CLEAR("u8icpy_s", src)

    /* at most RSIZE_MAX_STR bytes of src are examined */
    slen = _u8nlen_s_uchk(src, RSIZE_MAX_STR);
    if (unlikely(slen == RSIZE_MAX_STR)) {
        handle_error((char *)dest, dmax, "u8icpy_s: not enough space for src",
                     ESNOSPC);
        return RCNEGATE(ESNOSPC);
    }
    if (unlikely(CHK_OVRLP_BUTSAME(dest, dmax, src, slen + 1))) {
        handle_error((char *)dest, dmax, "u8icpy_s: overlapping objects",
                     ESOVRLP);
        return RCNEGATE(ESOVRLP);
    }
    if (unlikely(!u8_is_valid(src, slen))) {
        handle_error((char *)dest, dmax,
                     "u8icpy_s: illegal UTF-8 sequence in src", EILSEQ);
        return RCNEGATE(EILSEQ);
    }

    /* Normalize into a scratch buffer: the decomposed intermediate string
       may need more room than the composed result, and src may be dest. */
    cap = (slen + 1) * 4;
    if (cap > RSIZE_MAX_STR)
        cap = RSIZE_MAX_STR;
    else if (cap < 16)
        cap = 16;
    if (cap > sizeof(stackbuf)) {
        buf = (char8_t *)malloc(cap);
        if (unlikely(!buf)) {
            handle_error((char *)dest, dmax, "u8icpy_s: Cannot allocate memory",
                         ENOMEM);
            return RCNEGATE(ENOMEM);
        }
    }

    rc = _u8norm_s_chk(buf, cap, src, WCSNORM_NFC, &len, BOS_UNKNOWN);
    if (unlikely(rc != EOK)) {
        /* the handler was already invoked by u8norm_s */
#ifdef SAFECLIB_STR_NULL_SLACK
        memset(dest, 0, dmax);
#else
        *dest = '\0';
#endif
    } else if (unlikely(len >= dmax)) {
        handle_error((char *)dest, dmax, "u8icpy_s: not enough space for src",
                     ESNOSPC);
        rc = RCNEGATE(ESNOSPC);
    } else {
        memcpy(dest, buf, len);
#ifdef SAFECLIB_STR_NULL_SLACK
        /* null slack to clear any data */
        memset(dest + len, 0, dmax - len);
#else
        dest[len] = '\0';
#endif
    }

    if (buf != stackbuf)
        free(buf);
    return rc;
}
