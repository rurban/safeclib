/*------------------------------------------------------------------
 * test_u8len_s
 * File 'extu8/u8len_s.c'
 * Lines executed:100.00% of 2
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_u8_lib.h"

int test_u8len_s(void);

#ifndef SAFECLIB_DISABLE_CONSTRAINT_HANDLER
static int h_calls;
static void test_handler(const char *restrict msg, void *restrict ptr,
                         errno_t error) {
    (void)msg;
    (void)ptr;
    (void)error;
    h_calls++;
}
#endif

int test_u8len_s(void) {
    rsize_t len;
    int errs = 0;

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty str")
    len = u8len_s(NULL);
    if (len != 0) {
        debug_printf("%s %u  len=%u, expected 0\n", __FUNCTION__, __LINE__,
                     (unsigned)len);
        errs++;
    }
#endif

    len = u8len_s((const char8_t *)"");
    if (len != 0) {
        debug_printf("%s %u  len=%u, expected 0\n", __FUNCTION__, __LINE__,
                     (unsigned)len);
        errs++;
    }

    len = u8len_s((const char8_t *)"hello");
    if (len != 5) {
        debug_printf("%s %u  len=%u, expected 5\n", __FUNCTION__, __LINE__,
                     (unsigned)len);
        errs++;
    }

    /* byte-length, not character count: e-acute is 2 bytes */
    len = u8len_s((const char8_t *)"h\xC3\xA9llo");
    if (len != 6) {
        debug_printf("%s %u  len=%u, expected 6\n", __FUNCTION__, __LINE__,
                     (unsigned)len);
        errs++;
    }

    /*--------------------------------------------------*/

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    /* not past the known size of an unterminated str */
    {
        char8_t str3[3];
        memcpy(str3, "abc", 3);
        len = u8len_s(str3);
        if (len != 3) {
            debug_printf("%s %u  len=%u, expected 3\n", __FUNCTION__, __LINE__,
                         (unsigned)len);
            errs++;
        }
    }
#endif

    /* the empty and a too long string are no constraint violations */
    {
        static volatile size_t usize = RSIZE_MAX_STR + 100;
        char8_t *ubuf = (char8_t *)malloc(usize);

#ifndef SAFECLIB_DISABLE_CONSTRAINT_HANDLER
        h_calls = 0;
        set_str_constraint_handler_s(test_handler);
#endif
        len = u8len_s((const char8_t *)"");
        if (len != 0) {
            debug_printf("%s %u  len=%u, expected 0\n", __FUNCTION__, __LINE__,
                         (unsigned)len);
            errs++;
        }
        if (ubuf) {
            memset(ubuf, 'a', usize - 1);
            ubuf[usize - 1] = '\0';
            len = u8len_s(ubuf);
            if (len != RSIZE_MAX_STR) {
                debug_printf("%s %u  len=%u, expected RSIZE_MAX_STR\n",
                             __FUNCTION__, __LINE__, (unsigned)len);
                errs++;
            }
            free(ubuf);
        }
#ifndef SAFECLIB_DISABLE_CONSTRAINT_HANDLER
        set_str_constraint_handler_s(NULL);
        if (h_calls != 0) {
            debug_printf("%s %u  %d handler calls\n", __FUNCTION__, __LINE__,
                         h_calls);
            errs++;
        }
#endif
    }

    return (errs);
}

int main(void) { return (test_u8len_s()); }
