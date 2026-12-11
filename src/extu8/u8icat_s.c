/*------------------------------------------------------------------
 * u8icat_s.c
 *
 * September 2020, Reini Urban
 *
 * Copyright (c) 2020 by Reini Urban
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
#endif

/**
 * @def u8icat_s(dest,dmax,src)
 * @brief
 *    The u8icat_s function appends the utf-8 string src to the end of the
 *    utf-8 normalized identifier-like dest, and normalizes the result to
 *    NFC. So a combining mark at the start of src is composed with the
 *    last character of dest. The result is null terminated.
 *    The mixed scripts and bidi restrictions for identifiers (TR36, TR39)
 *    are not checked yet.
 * @details
 *    All elements following the terminating null utf-8 character (if
 *    any) written by u8icat_s in the array of dmax characters
 *    pointed to by dest take unspeciﬁed values when u8icat_s
 *    returns.
 *    With SAFECLIB_STR_NULL_SLACK defined the rest is cleared with
 *    0.
 *
 * @param[out]  dest      pointer to a normalized utf-8 string that will be
 *                        extended by src if dmax allows. The resulting
 *                        utf-8 string is normalized and null terminated.
 * @param[in]   dmax      restricted maximum byte-length of the resulting
 *                        dest buffer, including the null.
 * @param[in]   src       pointer to the utf-8 string that will be
 *                        concatenated to identifier dest and normalized.
 *
 * @pre  Neither dest nor src shall be a null pointer
 * @pre  dmax shall not equal zero
 * @pre  dmax shall not be greater than RSIZE_MAX_STR and size of dest
 * @pre  dmax shall be greater than the byte-length of the normalized result.
 * @pre  The concatenated string shall be shorter than RSIZE_MAX_STR.
 * @pre  Copying shall not take place between objects that overlap
 *
 * @note C11 uses RSIZE_MAX, not RSIZE_MAX_STR.
 *
 * @return  If there is a runtime-constraint violation, then if dest is
 *          not a null pointer and dmax is greater than zero and not
 *          greater than RSIZE_MAX_STR, then u8icat_s nulls dest.
 * @retval  EOK        when successful operation, all the utf-8 characters
 *                     from src were appended to dest, and the normalized
 *                     result in dest is null terminated.
 * @retval  ESNULLP    when dest or src is a NULL pointer
 * @retval  ESZEROL    when dmax = 0
 * @retval  ESLEMAX    when dmax > RSIZE_MAX_STR
 * @retval  EOVERFLOW  when dmax > size of dest (optionally, when the compiler
 *                     knows the object_size statically)
 * @retval  ESLEWRNG   when dmax != size of dest and --enable-error-dmax
 * @retval  ESUNTERM   when dest not terminated in the first dmax utf-8
 *                     bytes
 * @retval  ESOVRLP    when src overlaps with dest
 * @retval  ESNOSPC    when the normalized result does not fit into dest, or
 *                     the concatenated string is not shorter than
 *                     RSIZE_MAX_STR
 * @retval  EILSEQ     when dest or src contains an illegal or truncated UTF-8
 *                     sequence
 * @retval  ENOMEM     when a scratch buffer could not be allocated
 * @retval  *          any error returned by u8norm_s() while normalizing
 *
 * @see
 *    u8icpy_s(), u8cat_s(), u8icmp_s(), u8norm_s()
 */
#ifdef FOR_DOXYGEN
errno_t u8icat_s(char8i_t *restrict dest, rsize_t dmax,
                 const char8_t *restrict src)
#else
EXPORT errno_t _u8icat_s_chk(char8i_t *restrict dest, rsize_t dmax,
                             const char8_t *restrict src, const size_t destbos)
#endif
{
    char8_t stackbuf[128];
    char8_t *buf = stackbuf;
    char8_t *heap = NULL;
    rsize_t dlen, slen;
    errno_t rc;

    CHK_DEST_NULL("u8icat_s")
    CHK_DMAX_ZERO("u8icat_s")
    if (destbos == BOS_UNKNOWN) {
        CHK_DMAX_MAX("u8icat_s", RSIZE_MAX_STR)
        BND_CHK_PTR_BOUNDS(dest, dmax);
    } else {
        CHK_DEST_OVR_CLEAR("u8icat_s", destbos)
    }
    CHK_SRC_NULL_CLEAR("u8icat_s", src)

    dlen = _u8nlen_s_uchk(dest, dmax);
    if (unlikely(dlen == dmax)) {
        handle_error((char *)dest, dmax, "u8icat_s: dest unterminated",
                     ESUNTERM);
        return RCNEGATE(ESUNTERM);
    }
    /* at most RSIZE_MAX_STR bytes of src are examined */
    slen = _u8nlen_s_uchk(src, RSIZE_MAX_STR);
    if (unlikely(CHK_OVRLP(dest, dmax, src, slen + 1))) {
        handle_error((char *)dest, dmax, "u8icat_s: overlapping objects",
                     ESOVRLP);
        return RCNEGATE(ESOVRLP);
    }

    if (dlen + slen + 1 > sizeof(stackbuf)) {
        heap = (char8_t *)malloc(dlen + slen + 1);
        if (!heap) {
            handle_error((char *)dest, dmax, "u8icat_s: Cannot allocate memory",
                         ENOMEM);
            return RCNEGATE(ENOMEM);
        }
        buf = heap;
    }
    memcpy(buf, dest, dlen);
    memcpy(buf + dlen, src, slen);
    buf[dlen + slen] = '\0';

    /* The concatenation of two NFC strings is not always NFC: validate and
       normalize the whole string. On errors dest is nulled. */
    rc = _u8icpy_s_chk(dest, dmax, buf, BOS_UNKNOWN);

    free(heap);
    return rc;
}
