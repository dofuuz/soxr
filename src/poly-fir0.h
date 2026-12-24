/* SoX Resampler Library      Copyright (c) 2007-16 robs@users.sourceforge.net
 * Licence for this file: LGPL v2.1                  See LICENCE for details. */

/* Resample using a non-interpolated poly-phase FIR with length LEN. */
/* Input must be followed by FIR_LENGTH-1 samples. */

#if SIMD_AVX || SIMD_SSE || SIMD_NEON
  #define N (FIR_LENGTH>>2)
  #define BEGINNING v4_t sum = vZero(); \
      v4_t const * const __restrict coefs = (v4_t *)COEFS + N * rem;
  #define _ sum = vMac(vLdu(at+j*4), coefs[j], sum), ++j;
  #define END vStorSum(output+i, sum)
  #define cc(n) case n: core(n); break
  #define CORE(n) switch (n) {cc(2); cc(3); cc(4); cc(5); cc(6); default: core(n);}
#else
  #define N FIR_LENGTH
  #define BEGINNING sample_t sum = 0; \
      sample_t const * const __restrict coefs = (sample_t *)COEFS + N * rem;
  #define _ sum += coefs[j]*at[j], ++j;
  #define END output[i] = sum
  #define CORE(n) core(n)
#endif

#define STEP_DIV_REM(d, r) do { \
    (r) += step_rem; \
    (d) += step_div; \
    if ((r) >= L) { (r) -= L; ++(d); } \
  } while (0)

#if (SIMD_AVX || SIMD_SSE || SIMD_NEON) && defined(HAVE_VSTOR_SUM4)
#define core(n) do { \
    v4_t const * const __restrict coefs_base = (v4_t const *)COEFS; \
    for (i = 0; i + 3 < num_out; i += 4) { \
      sample_t const * __restrict at0, * __restrict at1, * __restrict at2, * __restrict at3; \
      v4_t const * __restrict c0, * __restrict c1, * __restrict c2, * __restrict c3; \
      v4_t s0 = vZero(), s1 = vZero(), s2 = vZero(), s3 = vZero(); \
      int j; \
      at0 = input + div; c0 = coefs_base + (n) * rem; STEP_DIV_REM(div, rem); \
      at1 = input + div; c1 = coefs_base + (n) * rem; STEP_DIV_REM(div, rem); \
      at2 = input + div; c2 = coefs_base + (n) * rem; STEP_DIV_REM(div, rem); \
      at3 = input + div; c3 = coefs_base + (n) * rem; STEP_DIV_REM(div, rem); \
      for (j = 0; j < (n); ++j) { \
        s0 = vMac(vLdu(at0 + j * 4), c0[j], s0); \
        s1 = vMac(vLdu(at1 + j * 4), c1[j], s1); \
        s2 = vMac(vLdu(at2 + j * 4), c2[j], s2); \
        s3 = vMac(vLdu(at3 + j * 4), c3[j], s3); \
      } \
      vStorSum4(output + i, s0, s1, s2, s3); \
    } \
    for (; i < num_out; ++i) { \
      sample_t const * const __restrict at = input + div; \
      int j = 0; BEGINNING; CONVOLVE(n); END; \
      STEP_DIV_REM(div, rem); \
    } \
  } while (0)
#else
#define core(n) \
  for (i = 0; i < num_out; ++i) { \
    sample_t const * const __restrict at = input + div; \
    int j = 0; BEGINNING; CONVOLVE(n); END; \
    STEP_DIV_REM(div, rem); \
  }
#endif

static void FUNCTION(stage_t * p, fifo_t * output_fifo)
{
  int num_in = min(stage_occupancy(p), p->input_size);
  if (num_in) {
    sample_t const * input = stage_read_p(p);
    int const L = p->L, step = p->step.integer;
    int const step_div = step / L, step_rem = step % L;
    int div = p->at.integer / L, rem = p->at.integer % L;
    int i, num_out = (num_in * L - p->at.integer + step - 1) / step;
    sample_t * __restrict output = fifo_reserve(output_fifo, num_out);

    CORE(N);
    assert(i == num_out);
    fifo_read(&p->fifo, div, NULL);
    p->at.integer = rem;
  }
}

#undef STEP_DIV_REM

#undef _
#undef CORE
#undef cc
#undef core
#undef N
#undef BEGINNING
#undef MIDDLE
#undef END
#undef CONVOLVE
#undef FIR_LENGTH
#undef FUNCTION
