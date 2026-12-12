/* string_s.h -- Safe C Library: the C11 Annex K declarations for
   <string.h>, C11 K.3.7, for libc header hooks like newlib: <string.h>
   includes it with __STDC_WANT_LIB_EXT1__ 1. Plain declarations, without
   the compile-time checks of the safeclib headers. Links with -lsafec. */
#ifndef __SAFEC_STRING_S_H__
#define __SAFEC_STRING_S_H__

#include <safeclib/safe_ext1.h>

/* the safeclib headers declare them with their compile-time checks */
#if !defined(__SAFE_STR_LIB_H__) && !defined(__SAFE_MEM_LIB_H__)

#ifdef __cplusplus
extern "C" {
#endif

errno_t _memcpy_s_chk(void *__restrict dest, rsize_t dmax,
                      const void *__restrict src, rsize_t slen,
                      const size_t destbos, const size_t srcbos);
#define memcpy_s(dest, dmax, src, slen)                                        \
    _memcpy_s_chk(dest, dmax, src, slen, __SAFEC_BOS_UNKNOWN,                  \
                  __SAFEC_BOS_UNKNOWN)
errno_t _memmove_s_chk(void *dest, rsize_t dmax, const void *src, rsize_t slen,
                       const size_t destbos, const size_t srcbos);
#define memmove_s(dest, dmax, src, slen)                                       \
    _memmove_s_chk(dest, dmax, src, slen, __SAFEC_BOS_UNKNOWN,                 \
                   __SAFEC_BOS_UNKNOWN)
errno_t _strcpy_s_chk(char *__restrict dest, rsize_t dmax,
                      const char *__restrict src, const size_t destbos);
#define strcpy_s(dest, dmax, src)                                              \
    _strcpy_s_chk(dest, dmax, src, __SAFEC_BOS_UNKNOWN)
errno_t _strncpy_s_chk(char *__restrict dest, rsize_t dmax,
                       const char *__restrict src, rsize_t slen,
                       const size_t destbos, const size_t srcbos);
#define strncpy_s(dest, dmax, src, slen)                                       \
    _strncpy_s_chk(dest, dmax, src, slen, __SAFEC_BOS_UNKNOWN,                 \
                   __SAFEC_BOS_UNKNOWN)
errno_t _strcat_s_chk(char *__restrict dest, rsize_t dmax,
                      const char *__restrict src, size_t destbos);
#define strcat_s(dest, dmax, src)                                              \
    _strcat_s_chk(dest, dmax, src, __SAFEC_BOS_UNKNOWN)
errno_t _strncat_s_chk(char *__restrict dest, rsize_t dmax,
                       const char *__restrict src, rsize_t slen, size_t destbos,
                       const size_t srcbos);
#define strncat_s(dest, dmax, src, slen)                                       \
    _strncat_s_chk(dest, dmax, src, slen, __SAFEC_BOS_UNKNOWN,                 \
                   __SAFEC_BOS_UNKNOWN)
char *_strtok_s_chk(char *__restrict dest, rsize_t *__restrict dmaxp,
                    const char *__restrict delim, char **__restrict ptr,
                    const size_t destbos);
#define strtok_s(dest, dmaxp, delim, ptr)                                      \
    _strtok_s_chk(dest, dmaxp, delim, ptr, __SAFEC_BOS_UNKNOWN)
errno_t _memset_s_chk(void *dest, rsize_t dmax, int value, rsize_t n,
                      const size_t destbos);
#define memset_s(dest, dmax, value, n)                                         \
    _memset_s_chk(dest, dmax, value, n, __SAFEC_BOS_UNKNOWN)
errno_t _strerror_s_chk(char *dest, rsize_t dmax, errno_t errnum,
                        const size_t destbos);
#define strerror_s(dest, dmax, errnum)                                         \
    _strerror_s_chk(dest, dmax, errnum, __SAFEC_BOS_UNKNOWN)
size_t strerrorlen_s(errno_t errnum);
rsize_t _strnlen_s_chk(const char *str, rsize_t smax, size_t strbos);
#define strnlen_s(str, smax) _strnlen_s_chk(str, smax, __SAFEC_BOS_UNKNOWN)

#ifdef __cplusplus
}
#endif

#endif /* !__SAFE_STR_LIB_H__ */

#endif /* __SAFEC_STRING_S_H__ */
