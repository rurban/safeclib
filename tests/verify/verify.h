/* Common helpers for the bounded model checker tests in tests/verify/.
 *
 * make verify compiles and runs each test natively with fixed values, then
 * checks it with esbmc (or cbmc) with -DVERIFY_NONDET, where the NONDET_*
 * values are unconstrained except for the ASSUME()s. The model checker also
 * proves the absence of out-of-bounds accesses, NULL dereferences and signed
 * overflows in the library code reached.
 *
 * Each test #includes the library sources it needs: esbmc 8.9 crashes when
 * merging several translation units, so every test is a single one. This
 * header includes the sources every function needs.
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef SAFECLIB_VERIFY_H
#define SAFECLIB_VERIFY_H

#include <assert.h>
#include <stdbool.h>
#include <string.h>

#ifdef VERIFY_NONDET
/* The nondet arguments are never compile-time constants, so the header
   macros must take the checking _chk path. esbmc evaluates the operands of
   __builtin_constant_p(ok) && (ok) at run-time, e.g. __builtin_strlen() of
   an unterminated src. */
#define __builtin_constant_p(x) 0
int nondet_int(void);
unsigned int nondet_uint(void);
_Bool nondet_bool(void);
char nondet_char(void);
#ifdef __CPROVER__
#define ASSUME(cond) __CPROVER_assume(cond)
#else
#define ASSUME(cond) __ESBMC_assume(cond)
#endif
#define NONDET_INT(fixed) nondet_int()
#define NONDET_UINT(fixed) nondet_uint()
#define NONDET_BOOL(fixed) nondet_bool()
#define NONDET_CHAR(fixed) nondet_char()
/* every element of the array buf nondet */
#define NONDET_ARRAY(buf, ...)                                                 \
    do {                                                                       \
        unsigned _i;                                                           \
        for (_i = 0; _i < sizeof(buf) / sizeof(*(buf)); _i++)                  \
            (buf)[_i] = nondet_int();                                          \
    } while (0)
#else
#define ASSUME(cond) ((void)0)
#define NONDET_INT(fixed) (fixed)
#define NONDET_UINT(fixed) (fixed)
#define NONDET_BOOL(fixed) (fixed)
#define NONDET_CHAR(fixed) (fixed)
/* the array buf from the initializer (a string literal or {...}), the rest
   0 */
#define NONDET_ARRAY(buf, ...)                                                 \
    do {                                                                       \
        static const __typeof__(*(buf)) _fixed[] = __VA_ARGS__;                \
        memset(buf, 0, sizeof(buf));                                           \
        memcpy(buf, _fixed,                                                    \
               sizeof(_fixed) < sizeof(buf) ? sizeof(_fixed) : sizeof(buf));   \
    } while (0)
#endif

/* the library sources every test needs */
#include "str/safe_str_constraint.c"
#include "str/strnlen_s.c"
#include "mem/safe_mem_constraint.c"
#include "ignore_handler_s.c"
#include "abort_handler_s.c"

#endif
