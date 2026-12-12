/* wchar_s.h -- Safe C Library: the C11 Annex K declarations for
   the wide string and memory functions of <wchar.h>, C11 K.3.9.2,
   for libc header hooks like newlib: <wchar.h>
   includes it with __STDC_WANT_LIB_EXT1__ 1. Plain declarations, without
   the compile-time checks of the safeclib headers. Links with -lsafec. */
#ifndef __SAFEC_WCHAR_S_H__
#define __SAFEC_WCHAR_S_H__

#include <wchar.h>
#include <safeclib/safe_ext1.h>

/* the safeclib headers declare them with their compile-time checks */
#if !defined(__SAFE_STR_LIB_H__) && !defined(__SAFE_MEM_LIB_H__)

#ifdef __cplusplus
extern "C" {
#endif

errno_t _wcscpy_s_chk(wchar_t *__restrict dest, rsize_t dmax,
                      const wchar_t *__restrict src, const size_t destbos);
#define wcscpy_s(dest, dmax, src)                                              \
    _wcscpy_s_chk(dest, dmax, src, __SAFEC_BOS_UNKNOWN)
errno_t _wcsncpy_s_chk(wchar_t *__restrict dest, rsize_t dmax,
                       const wchar_t *__restrict src, rsize_t slen,
                       const size_t destbos, const size_t srcbos);
#define wcsncpy_s(dest, dmax, src, slen)                                       \
    _wcsncpy_s_chk(dest, dmax, src, slen, __SAFEC_BOS_UNKNOWN,                 \
                   __SAFEC_BOS_UNKNOWN)
errno_t _wmemcpy_s_chk(wchar_t *__restrict dest, rsize_t dmax,
                       const wchar_t *__restrict src, rsize_t smax,
                       const size_t destbos, const size_t srcbos);
#define wmemcpy_s(dest, dmax, src, smax)                                       \
    _wmemcpy_s_chk(dest, dmax, src, smax, __SAFEC_BOS_UNKNOWN,                 \
                   __SAFEC_BOS_UNKNOWN)
errno_t _wmemmove_s_chk(wchar_t *dest, rsize_t dmax, const wchar_t *src,
                        rsize_t smax, const size_t destbos,
                        const size_t srcbos);
#define wmemmove_s(dest, dmax, src, smax)                                      \
    _wmemmove_s_chk(dest, dmax, src, smax, __SAFEC_BOS_UNKNOWN,                \
                    __SAFEC_BOS_UNKNOWN)
errno_t _wcscat_s_chk(wchar_t *__restrict dest, rsize_t dmax,
                      const wchar_t *__restrict src, const size_t destbos);
#define wcscat_s(dest, dmax, src)                                              \
    _wcscat_s_chk(dest, dmax, src, __SAFEC_BOS_UNKNOWN)
errno_t _wcsncat_s_chk(wchar_t *__restrict dest, rsize_t dmax,
                       const wchar_t *__restrict src, rsize_t slen,
                       const size_t destbos, const size_t srcbos);
#define wcsncat_s(dest, dmax, src, slen)                                       \
    _wcsncat_s_chk(dest, dmax, src, slen, __SAFEC_BOS_UNKNOWN,                 \
                   __SAFEC_BOS_UNKNOWN)
wchar_t *_wcstok_s_chk(wchar_t *__restrict dest, rsize_t *__restrict dmaxp,
                       const wchar_t *__restrict delim,
                       wchar_t **__restrict ptr, const size_t destbos);
#define wcstok_s(dest, dmaxp, delim, ptr)                                      \
    _wcstok_s_chk(dest, dmaxp, delim, ptr, __SAFEC_BOS_UNKNOWN)
size_t _wcsnlen_s_chk(const wchar_t *str, size_t smax, size_t srcbos);
#define wcsnlen_s(str, smax) _wcsnlen_s_chk(str, smax, __SAFEC_BOS_UNKNOWN)

#ifdef __cplusplus
}
#endif

#endif /* !__SAFE_STR_LIB_H__ */

#endif /* __SAFEC_WCHAR_S_H__ */
