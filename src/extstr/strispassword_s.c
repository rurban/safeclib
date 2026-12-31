/*------------------------------------------------------------------
 * strispassword_s.c
 *
 * October 2008, Bo Berry
 *
 * Copyright (c) 2008-2011, 2013 by Cisco Systems, Inc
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

#ifndef FOR_DOXYGEN
/* The dest/dmax constraints are already checked by _strispassword_s_chk or
   proven at compile-time. GH #48 */
EXPORT bool _strispassword_s_uchk(const char *dest, rsize_t dmax) {
    const char *orig_dest = dest;
    uint32_t cnt_all;
    uint32_t cnt_lowercase;
    uint32_t cnt_uppercase;
    uint32_t cnt_numbers;
    uint32_t cnt_specials;

    if (unlikely(dmax < SAFE_STR_PASSWORD_MIN_LENGTH)) {
        invoke_safe_str_constraint_handler("strispassword_s: "
                                           "dest is too short",
                                           (void *)dest, ESLEMIN);
        return (false);
    }

    if (unlikely(*dest == '\0')) {
        return (false);
    }

    cnt_all = cnt_lowercase = cnt_uppercase = 0;
    cnt_numbers = cnt_specials = 0;

    while (dmax && *dest) {
        dmax--;

        cnt_all++;

        if ((*dest >= '0') && (*dest <= '9')) {
            cnt_numbers++;
        } else if ((*dest >= 'a') && (*dest <= 'z')) {
            cnt_lowercase++;
        } else if ((*dest >= 'A') && (*dest <= 'Z')) {
            cnt_uppercase++;

            /* allow all specials */
        } else if ((*dest >= 33) && (*dest <= 47)) {
            cnt_specials++;
        } else if ((*dest >= 58) && (*dest <= 64)) {
            cnt_specials++;
        } else if ((*dest >= 91) && (*dest <= 94)) {
            cnt_specials++;
        } else if ((*dest >= 95) && (*dest <= 96)) {
            cnt_specials++;
        } else if ((*dest >= 123) && (*dest <= 126)) {
            cnt_specials++;
        } else {
            /* illegal char in password string */
            return (false);
        }
        dest++;
    }

    if (unlikely(dmax == 0)) {
        invoke_safe_str_constraint_handler(
            "strispassword_s: dest is unterminated", (void *)orig_dest,
            ESUNTERM);
        return (false);
    }

    if (cnt_all < SAFE_STR_PASSWORD_MAX_LENGTH &&
        cnt_numbers >= SAFE_STR_MIN_NUMBERS &&
        cnt_lowercase >= SAFE_STR_MIN_LOWERCASE &&
        cnt_uppercase >= SAFE_STR_MIN_UPPERCASE &&
        cnt_specials >= SAFE_STR_MIN_SPECIALS) {
        return (true);
    } else {
        return (false);
    }
}
#endif

/**
 * @def strispassword_s(dest,dmax)
 * @brief
 *    This function validates the make-up of a password string.
 * @details
 *  - Password can have maximum SAFE_STR_PASSWORD_MAX_LENGTH-1 characters \n
 *  - The minimum length is not checked by itself, only via the sum of the
 *    following minimum counts (6) \n
 *  - Password must have at least SAFE_STR_MIN_LOWERCASE lower case characters
 * \n
 *  - Password must have at least SAFE_STR_MIN_UPPERCASE upper case characters
 * \n
 *  - Password must have at least SAFE_STR_MIN_NUMBERS numbers \n
 *  - Password must have at least SAFE_STR_MIN_SPECIALS special characters
 *
 * @remark EXTENSION TO
 *    ISO/IEC TR 24731, Programming languages, environments
 *    and system software interfaces, Extensions to the C Library,
 *    Part I: Bounds-checking interfaces
 *
 * @param  dest  pointer to password string
 * @param  dmax  maximum length of password string
 *
 * @pre  dest shall not be a null pointer.
 * @pre  dmax >= SAFE_STR_PASSWORD_MIN_LENGTH (6)
 * @pre  dmax <= SAFE_STR_PASSWORD_MAX_LENGTH (32). When the compiler knows
 *       the size of dest, dmax is only checked against this size instead.
 * @pre  dest shall be terminated within dmax characters
 *
 * @return  true   when string is a valid password
 * @return  false  when string does not meet requirements or an error occurred
 *
 * @see
 *    strzero_s()
 */
#ifdef FOR_DOXYGEN
bool strispassword_s(const char *dest, rsize_t dmax)
#else
EXPORT bool _strispassword_s_chk(const char *dest, rsize_t dmax,
                                 const size_t destbos)
#endif
{
    CHK_DEST_DMAX_BOOL("strispassword_s", SAFE_STR_PASSWORD_MAX_LENGTH)

    return _strispassword_s_uchk(dest, dmax);
}
