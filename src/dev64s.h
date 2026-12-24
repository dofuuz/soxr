/* SoX Resampler Library      Copyright (c) 2007-16 robs@users.sourceforge.net
 * Licence for this file: LGPL v2.1                  See LICENCE for details. */

#if !defined soxr_dev64s_included
#define soxr_dev64s_included

#if defined __GNUC__
  #define SIMD_INLINE(T) static __inline T __attribute__((always_inline))
  #define vAlign __attribute__((aligned (32)))
#elif defined _MSC_VER
  #define SIMD_INLINE(T) static __forceinline T
  #define vAlign __declspec(align(32))
#else
  #define SIMD_INLINE(T) static __inline T
#endif

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(i386) || defined(_M_IX86)

#include <immintrin.h>

#if defined __AVX__

#define vZero()      _mm256_setzero_pd()
#define vSet1(a)     _mm256_set_pd(0,0,0,a)
#define vMul(a,b)    _mm256_mul_pd(a,b)
#define vAdd(a,b)    _mm256_add_pd(a,b)
#define vMac(a,b,c)  vAdd(vMul(a,b),c) /* Note: gcc -mfma will `fuse' these */
#define vLds(a)      _mm256_set1_pd(a)
#define vLd(a)       _mm256_load_pd(a)
#define vLdu(a)      _mm256_loadu_pd(a)

typedef __m256d v4_t;

SIMD_INLINE(void) vStorSum(double * a, v4_t b) {
  __m128d lo = _mm256_castpd256_pd128(b);
  __m128d hi = _mm256_extractf128_pd(b, 1);
  __m128d s01 = _mm_add_sd(lo, _mm_unpackhi_pd(lo, lo));
  __m128d s23 = _mm_add_sd(hi, _mm_unpackhi_pd(hi, hi));
  _mm_store_sd(a, _mm_add_sd(s01, s23));}

#define HAVE_VSTOR_SUM4 1
SIMD_INLINE(void) vStorSum4(double * a, v4_t s0, v4_t s1, v4_t s2, v4_t s3) {
  v4_t t01 = _mm256_add_pd(_mm256_unpacklo_pd(s0, s1), _mm256_unpackhi_pd(s0, s1));
  v4_t t23 = _mm256_add_pd(_mm256_unpacklo_pd(s2, s3), _mm256_unpackhi_pd(s2, s3));
  v4_t lo = _mm256_permute2f128_pd(t01, t23, 0x20);
  v4_t hi = _mm256_permute2f128_pd(t01, t23, 0x31);
  _mm256_storeu_pd(a, _mm256_add_pd(lo, hi));}

#endif

#endif

#endif
