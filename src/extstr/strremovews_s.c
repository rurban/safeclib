/*------------------------------------------------------------------
 * strremovews_s.c
 *
 * November 2008, Bo Berry
 *
 * Copyright (c) 2008-2011 by Cisco Systems, Inc
 * All rights resevered.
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

#ifndef FOR_DOXYGEN
/* The dest/dmax constraints are already checked by _strremovews_s_chk or proven
   at compile-time. GH #48 */
EXPORT errno_t _strremovews_s_uchk(char *dest, rsize_t dmax) {
    char *orig_dest;
    char *orig_end;
    rsize_t orig_dmax;

    /*
     * corner case, a dmax of one requires a null
     */
    if (*dest == '\0' || dmax <= RSIZE_MIN_STR) {
        *dest = '\0';
        return (EOK);
    }

    orig_dest = dest;
    orig_dmax = dmax;

    /*
     * scan the string to be sure it is properly terminated
     */
    while (dmax && *dest) {
        dmax--;
        dest++;
    }
    if (unlikely(dmax == 0)) {
        while (orig_dmax) {
            *orig_dest++ = '\0';
            orig_dmax--;
        }

        invoke_safe_str_constraint_handler(
            "strremovews_s: dest is unterminated", NULL, ESUNTERM);
        return (ESUNTERM);
    }

    /*
     * find first non-white space char
     */
    orig_end = dest - 1;
    dest = orig_dest;
    while ((*dest == ' ') || (*dest == '\t')) {
        dest++;
    }

    /*
     * shift the text over the leading spaces
     */
    if (orig_dest != dest && *dest) {
        char *wp = orig_dest;
        while (*dest) {
            *wp++ = *dest;
            *dest++ = ' ';
        }
        *dest = '\0';
    }

    /*
     * strip trailing whitespace
     */
    dest = orig_end;
    while ((*dest == ' ') || (*dest == '\t')) {
        *dest = '\0';
        if (dest == orig_dest) {
            break;
        }
        dest--;
    }

    return (EOK);
}
#endif

/**
 * @def strremovews_s(dest,dmax)
 * @brief
 *    Removes beginning and trailing whitespace from the string pointed to by
 *    dest by shifting the text left over writting the beginning whitespace
 *    (space or tab).
 *
 * @details
 *    The shifted-trimmed text is zero terminated.
 *    The text is shifted so the original pointer can continue to be used. This
 *    is useful when the memory was malloc'ed and will need to be freed.
 *    With dmax = 1 dest is set to the empty string.
 *
 * @remark EXTENSION TO
 *    ISO/IEC TR 24731, Programming languages, environments
 *    and system software interfaces, Extensions to the C Library,
 *    Part I: Bounds-checking interfaces
 *
 * @param[out]  dest  pointer to string to left justify
 * @param[in]   dmax  restricted maximum length of string
 *
 * @pre  dest shall not be a null pointer.
 * @pre  dmax shall not be 0
 * @pre  dmax shall not be greater than RSIZE_MAX_STR and size of dest
 * @pre  dest shall be zero terminated, unless dmax is 1
 *
 * @retval  EOK        when successful operation. Also with dmax = 1,
 *                     even if dest was not zero terminated.
 * @retval  ESNULLP    when dest is NULL pointer
 * @retval  ESZEROL    when dmax = 0
 * @retval  ESLEMAX    when dmax > RSIZE_MAX_STR
 * @retval  EOVERFLOW  when dmax > size of dest (optionally, when the compiler
 *                     knows the object_size statically)
 * @retval  ESLEWRNG   when dmax != sizeof(dest) and --enable-error-dmax
 * @retval  ESUNTERM   when dest was not zero terminated and dmax > 1.
 *                     dest is nulled then.
 *
 * @see
 *    strljustify_s(),
 *
 */
#ifdef FOR_DOXYGEN
errno_t strremovews_s(char *dest, rsize_t dmax)
#else
EXPORT errno_t _strremovews_s_chk(char *dest, rsize_t dmax,
                                  const size_t destbos)
#endif
{
    CHK_DEST_NULL("strremovews_s")
    CHK_DMAX_ZERO("strremovews_s")
    if (destbos == BOS_UNKNOWN) {
        CHK_DMAX_MAX("strremovews_s", RSIZE_MAX_STR)
        BND_CHK_PTR_BOUNDS(dest, dmax);
    } else {
        CHK_DEST_OVR("strremovews_s", destbos)
    }

    return _strremovews_s_uchk(dest, dmax);
}
