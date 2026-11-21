#ifndef H8_COMPILER_H
#define H8_COMPILER_H

/* Compiler portability shim.
 *
 * Only cl.exe (MSVC without clang) takes the first branch. GCC, Clang and
 * clang-cl get macros that expand to exactly the tokens the sources used
 * before this header existed, so their objects are unchanged.
 *
 * cl.exe also needs /experimental:c11atomics for <stdatomic.h>. */

#if defined(_MSC_VER) && !defined(__clang__)

#include <intrin.h>

static __forceinline int h8_msvc_ctzll(unsigned long long value) {
  unsigned long index;
  _BitScanForward64(&index, value);
  return (int)index;
}

static __forceinline int h8_msvc_clzll(unsigned long long value) {
  unsigned long index;
  _BitScanReverse64(&index, value);
  return 63 - (int)index;
}

/* Portable popcount: no POPCNT instruction requirement. */
static __forceinline int h8_msvc_popcountll(unsigned long long value) {
  value = value - ((value >> 1) & 0x5555555555555555ull);
  value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
  value = (value + (value >> 4)) & 0x0f0f0f0f0f0f0f0full;
  return (int)((value * 0x0101010101010101ull) >> 56);
}

/* GCC builtins used by HZ8; undefined for a zero argument, as with GCC. */
#define __builtin_ctzll(value) h8_msvc_ctzll((unsigned long long)(value))
#define __builtin_clzll(value) h8_msvc_clzll((unsigned long long)(value))
#define __builtin_popcountll(value) h8_msvc_popcountll((unsigned long long)(value))
#define __builtin_expect(expr, expected) (expr)
#define __builtin_unreachable() __assume(0)

/* MSVC places alignment before the type, not after the declarator. */
#define H8_CACHELINE_ALIGN_PREFIX __declspec(align(64))
#define H8_MAYBE_UNUSED
#define H8_ALWAYS_INLINE __forceinline

#endif

#if !defined(H8_CACHELINE_ALIGN_PREFIX)
#define H8_CACHELINE_ALIGN_PREFIX
#endif
#if !defined(H8_MAYBE_UNUSED)
#define H8_MAYBE_UNUSED __attribute__((unused))
#endif
#if !defined(H8_ALWAYS_INLINE)
#define H8_ALWAYS_INLINE __attribute__((always_inline))
#endif

#endif
