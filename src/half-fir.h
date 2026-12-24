/* SoX Resampler Library      Copyright (c) 2007-16 robs@users.sourceforge.net
 * Licence for this file: LGPL v2.1                  See LICENCE for details. */

/* Decimate by 2 using a FIR with odd length (LEN). */
/* Input must be preceded and followed by LEN >> 1 samples. */

#define COEFS ((sample_t const *)p->coefs)

#if SIMD_SSE
  #define BEGINNING v4_t sum, q1, q2, t
  #define ____ \
    q1 = _mm_shuffle_ps(t=vLdu(input+2*j),vLdu(input+2*j+4),_MM_SHUFFLE(3,1,3,1)); \
    q2 = _mm_shuffle_ps(vLdu(input-2*j-4),vLdu(input-2*j-8),_MM_SHUFFLE(1,3,1,3)); \
    sum = vAdd(j? sum : vMul(vSet1(.5), t), vMul(vAdd(q1, q2), vLd(COEFS+j))); \
    j += 4;
  #define __ \
    q1 = _mm_shuffle_ps(vLdu(input+2*j), vLdu(input-2*j-4), _MM_SHUFFLE(1,3,3,1)); \
    q2 = _mm_loadl_pi(q2, (__m64*)(COEFS+j)), q2 = _mm_movelh_ps(q2, q2); \
    sum = vAdd(sum, vMul(q1, q2)); \
    j += 2;
  #define _ \
    q1 = _mm_add_ss(_mm_load_ss(input+2*j+1), _mm_load_ss(input-2*j-1)); \
    sum = _mm_add_ss(sum, _mm_mul_ss(q1, _mm_load_ss(COEFS+j))); \
    ++j;
  #define END vStorSum(output+i, sum)
/* #elif SIMD_NEON; No need: gcc -O3 does a good job by itself. */
#else
  #define BEGINNING sample_t sum = input[0] * .5f
  #define ____ __ __
  #define __ _ _
  #define _ sum += (input[-(2*j +1)] + input[(2*j +1)]) * COEFS[j], ++j;
  #define END output[i] = sum
#endif



static void FUNCTION_H(stage_t * p, fifo_t * output_fifo)
{
  sample_t const * __restrict input = stage_read_p(p);
  int num_in = min(stage_occupancy(p), p->input_size);
  int i, num_out = (num_in + 1) >> 1;
  sample_t * __restrict output = fifo_reserve(output_fifo, num_out);

#if SIMD_AVX
  /* Vectorize across 8 consecutive output samples (2 x __m256d) per step via
   * single-pass L1-tiled even/odd deinterleaving, preserving exact scalar
   * per-tap summation order (0 ULP at -ffp-contract=off). */
  enum { TILE = 64, MAX_PAD = 16 };
  sample_t const * const __restrict coefs = COEFS;
  int const pad = p->n; /* 8..13 for double-precision half-band filters */
  double odd_buf[TILE + 2 * MAX_PAD];
  double ev_buf[TILE];
  __m256d const half = _mm256_set1_pd(0.5);

  i = 0;
  if (pad <= MAX_PAD) {
    while (i + 7 < num_out) {
      int const blk = min(TILE, (num_out - i) & ~7);
      int const trail = pad - 1; /* rightmost tap needed is input[2*(blk-1) + 2*pad - 1] */
      int k;
      sample_t const * src = input - 2 * pad;

      /* Leading odd halo [-pad .. -1] */
      for (k = 0; k + 3 < pad; k += 4, src += 8) {
        __m256d a0 = _mm256_loadu_pd(src);
        __m256d a1 = _mm256_loadu_pd(src + 4);
        __m256d lo = _mm256_permute2f128_pd(a0, a1, 0x20);
        __m256d hi = _mm256_permute2f128_pd(a0, a1, 0x31);
        _mm256_storeu_pd(odd_buf + k, _mm256_unpackhi_pd(lo, hi));
      }
      for (; k < pad; ++k, src += 2)
        odd_buf[k] = src[1];

      /* Single-pass deinterleave of main tile [0 .. blk-1] */
      src = input;
      for (k = 0; k < blk; k += 4, src += 8) {
        __m256d a0 = _mm256_loadu_pd(src);
        __m256d a1 = _mm256_loadu_pd(src + 4);
        __m256d lo = _mm256_permute2f128_pd(a0, a1, 0x20);
        __m256d hi = _mm256_permute2f128_pd(a0, a1, 0x31);
        _mm256_storeu_pd(ev_buf + k, _mm256_unpacklo_pd(lo, hi));
        _mm256_storeu_pd(odd_buf + pad + k, _mm256_unpackhi_pd(lo, hi));
      }

      /* Trailing odd halo [blk .. blk + pad - 2] (strictly <= 2*num_out + 2*pad - 3) */
      for (k = 0; k + 3 < trail; k += 4, src += 8) {
        __m256d a0 = _mm256_loadu_pd(src);
        __m256d a1 = _mm256_loadu_pd(src + 4);
        __m256d lo = _mm256_permute2f128_pd(a0, a1, 0x20);
        __m256d hi = _mm256_permute2f128_pd(a0, a1, 0x31);
        _mm256_storeu_pd(odd_buf + pad + blk + k, _mm256_unpackhi_pd(lo, hi));
      }
      for (; k < trail; ++k, src += 2)
        odd_buf[pad + blk + k] = src[1];

      /* Statically unrolled symmetric tap accumulation across 8 outputs at once */
      for (k = 0; k < blk; k += 8) {
        double const * const odd_c = odd_buf + pad + k;
        __m256d s0 = _mm256_mul_pd(_mm256_loadu_pd(ev_buf + k), half);
        __m256d s1 = _mm256_mul_pd(_mm256_loadu_pd(ev_buf + k + 4), half);
        int j = 0;
  #undef _
  #define _ { \
          __m256d c_ = _mm256_set1_pd(coefs[j]); \
          __m256d n0_ = _mm256_loadu_pd(odd_c - 1 - j); \
          __m256d p0_ = _mm256_loadu_pd(odd_c + j); \
          __m256d n1_ = _mm256_loadu_pd(odd_c + 3 - j); \
          __m256d p1_ = _mm256_loadu_pd(odd_c + 4 + j); \
          s0 = _mm256_add_pd(s0, _mm256_mul_pd(_mm256_add_pd(n0_, p0_), c_)); \
          s1 = _mm256_add_pd(s1, _mm256_mul_pd(_mm256_add_pd(n1_, p1_), c_)); \
          ++j; }
        CONVOLVE;
  #undef _
  #define _ sum += (input[-(2*j +1)] + input[(2*j +1)]) * COEFS[j], ++j;
        _mm256_storeu_pd(output + i + k, s0);
        _mm256_storeu_pd(output + i + k + 4, s1);
      }
      i += blk;
      input += 2 * blk;
    }
  }
  for (; i < num_out; ++i, input += 2) {
    int j = 0;
    BEGINNING; CONVOLVE; END;
  }
#else
  for (i = 0; i < num_out; ++i, input += 2) {
    int j = 0;
    BEGINNING; CONVOLVE; END;
  }
#endif
  fifo_read(&p->fifo, 2 * num_out, NULL);
}



#undef _
#undef __
#undef ____
#undef BEGINNING
#undef END
#undef COEFS
#undef CONVOLVE
#undef FUNCTION_H
