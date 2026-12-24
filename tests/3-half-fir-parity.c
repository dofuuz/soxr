/* SoX Resampler Library      Copyright (c) 2007-18 robs@users.sourceforge.net
 * Licence for this file: LGPL v2.1                  See LICENCE for details. */

/* Exercises double-precision half-band decimation stages (h8..h13) across
 * multiple precisions and odd/even streaming chunk boundaries (1..4097). */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <soxr.h>

static void check_case(double irate, double orate, unsigned long recipe, size_t chunk_len)
{
  soxr_error_t err = 0;
  soxr_io_spec_t io = soxr_io_spec(SOXR_FLOAT64_I, SOXR_FLOAT64_I);
  soxr_quality_spec_t q = soxr_quality_spec(recipe, SOXR_DOUBLE_PRECISION);
  soxr_runtime_spec_t rt = soxr_runtime_spec(1);
  soxr_t s = soxr_create(irate, orate, 1, &err, &io, &q, &rt);
  enum { TOTAL_IN = 8192 };
  double * in = malloc(TOTAL_IN * sizeof(double));
  double * out_stream = malloc(TOTAL_IN * sizeof(double));
  double * out_oneshot = malloc(TOTAL_IN * sizeof(double));
  size_t i, pos = 0, odone_total = 0, odone_one = 0;
  assert(s && !err && in && out_stream && out_oneshot);

  /* Clean low-frequency sine well inside passband (f = orate / 16). */
  for (i = 0; i < TOTAL_IN; ++i)
    in[i] = 0.75 * sin(2.0 * 3.14159265358979323846 * (double)i * (orate / 16.0) / irate);

  /* Oneshot reference */
  err = soxr_oneshot(irate, orate, 1, in, TOTAL_IN, NULL,
      out_oneshot, TOTAL_IN, &odone_one, &io, &q, &rt);
  assert(!err && odone_one > 0);

  /* Streaming in chunk_len blocks (exercises odd/even num_in and tile tails) */
  while (pos < TOTAL_IN) {
    size_t n = TOTAL_IN - pos;
    size_t idone = 0, odone = 0;
    if (n > chunk_len) n = chunk_len;
    err = soxr_process(s, in + pos, n, &idone,
        out_stream + odone_total, TOTAL_IN - odone_total, &odone);
    assert(!err);
    pos += idone;
    odone_total += odone;
  }
  {
    size_t odone = 0;
    do {
      err = soxr_process(s, NULL, 0, NULL,
          out_stream + odone_total, TOTAL_IN - odone_total, &odone);
      assert(!err);
      odone_total += odone;
    } while (odone > 0);
  }
  assert(odone_total == odone_one);

  /* Streaming must match oneshot bit-for-bit, and steady-state sine must match exact value. */
  for (i = 0; i < odone_one; ++i) {
    assert(out_stream[i] == out_oneshot[i]);
    if (i >= odone_one / 3 && i <= (2 * odone_one) / 3) {
      double expected = 0.75 * sin(2.0 * 3.14159265358979323846 * (double)i / 16.0);
      assert(fabs(out_oneshot[i] - expected) < 1e-4);
    }
  }
  free(in);
  free(out_stream);
  free(out_oneshot);
  soxr_delete(s);
}

int main(void)
{
  size_t chunks[] = {1, 7, 15, 16, 17, 127, 128, 129, 513};
  unsigned long recipes[] = {SOXR_MQ, SOXR_HQ, SOXR_24_BITQ, SOXR_VHQ, SOXR_32_BITQ};
  size_t ci, ri;
  for (ri = 0; ri < sizeof(recipes) / sizeof(recipes[0]); ++ri) {
    for (ci = 0; ci < sizeof(chunks) / sizeof(chunks[0]); ++ci) {
      check_case(384000, 48000, recipes[ri], chunks[ci]);
    }
    check_case(192000, 16000, recipes[ri], 131);
    check_case(192000, 44100, recipes[ri], 131);
  }
  return 0;
}
