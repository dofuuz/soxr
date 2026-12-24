/* SoX Resampler Library      Copyright (c) 2007-18 robs@users.sourceforge.net
 * Licence for this file: LGPL v2.1                  See LICENCE for details. */

/* Exercises non-interpolated rational polyphase FIR stages (poly-fir0.h) across
 * float32 and float64 engines, both upsampling and downsampling, and odd/even
 * streaming chunk boundaries (1..513) to cover 4-way SIMD loops and scalar tails. */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <soxr.h>

static void check_case_f64(double irate, double orate, unsigned long recipe, size_t chunk_len)
{
  soxr_error_t err = 0;
  soxr_io_spec_t io = soxr_io_spec(SOXR_FLOAT64_I, SOXR_FLOAT64_I);
  soxr_quality_spec_t q = soxr_quality_spec(recipe, SOXR_DOUBLE_PRECISION);
  soxr_runtime_spec_t rt = soxr_runtime_spec(1);
  soxr_t s = soxr_create(irate, orate, 1, &err, &io, &q, &rt);
  enum { TOTAL_IN = 4096 };
  size_t max_out = (size_t)((double)TOTAL_IN * (orate / irate) + 1024);
  double * in = malloc(TOTAL_IN * sizeof(double));
  double * out_stream = malloc(max_out * sizeof(double));
  double * out_oneshot = malloc(max_out * sizeof(double));
  size_t i, pos = 0, odone_total = 0, odone_one = 0;
  double f_sig = (irate < orate ? irate : orate) / 16.0;
  assert(s && !err && in && out_stream && out_oneshot);

  for (i = 0; i < TOTAL_IN; ++i)
    in[i] = 0.75 * sin(2.0 * 3.14159265358979323846 * (double)i * f_sig / irate);

  err = soxr_oneshot(irate, orate, 1, in, TOTAL_IN, NULL,
      out_oneshot, max_out, &odone_one, &io, &q, &rt);
  assert(!err && odone_one > 0);

  while (pos < TOTAL_IN) {
    size_t n = TOTAL_IN - pos;
    size_t idone = 0, odone = 0;
    if (n > chunk_len) n = chunk_len;
    err = soxr_process(s, in + pos, n, &idone,
        out_stream + odone_total, max_out - odone_total, &odone);
    assert(!err);
    pos += idone;
    odone_total += odone;
  }
  {
    size_t odone = 0;
    do {
      err = soxr_process(s, NULL, 0, NULL,
          out_stream + odone_total, max_out - odone_total, &odone);
      assert(!err);
      odone_total += odone;
    } while (odone > 0);
  }
  assert(odone_total == odone_one);

  for (i = 0; i < odone_one; ++i) {
    assert(out_stream[i] == out_oneshot[i]);
    if (i >= odone_one / 3 && i <= (2 * odone_one) / 3) {
      double expected = 0.75 * sin(2.0 * 3.14159265358979323846 * (double)i * f_sig / orate);
      assert(fabs(out_oneshot[i] - expected) < 1e-4);
    }
  }
  free(in);
  free(out_stream);
  free(out_oneshot);
  soxr_delete(s);
}

static void check_case_f32(double irate, double orate, unsigned long recipe, size_t chunk_len)
{
  soxr_error_t err = 0;
  soxr_io_spec_t io = soxr_io_spec(SOXR_FLOAT32_I, SOXR_FLOAT32_I);
  soxr_quality_spec_t q = soxr_quality_spec(recipe, 0);
  soxr_runtime_spec_t rt = soxr_runtime_spec(1);
  soxr_t s = soxr_create(irate, orate, 1, &err, &io, &q, &rt);
  enum { TOTAL_IN = 4096 };
  size_t max_out = (size_t)((double)TOTAL_IN * (orate / irate) + 1024);
  float * in = malloc(TOTAL_IN * sizeof(float));
  float * out_stream = malloc(max_out * sizeof(float));
  float * out_oneshot = malloc(max_out * sizeof(float));
  size_t i, pos = 0, odone_total = 0, odone_one = 0;
  double f_sig = (irate < orate ? irate : orate) / 16.0;
  assert(s && !err && in && out_stream && out_oneshot);

  for (i = 0; i < TOTAL_IN; ++i)
    in[i] = (float)(0.75 * sin(2.0 * 3.14159265358979323846 * (double)i * f_sig / irate));

  err = soxr_oneshot(irate, orate, 1, in, TOTAL_IN, NULL,
      out_oneshot, max_out, &odone_one, &io, &q, &rt);
  assert(!err && odone_one > 0);

  while (pos < TOTAL_IN) {
    size_t n = TOTAL_IN - pos;
    size_t idone = 0, odone = 0;
    if (n > chunk_len) n = chunk_len;
    err = soxr_process(s, in + pos, n, &idone,
        out_stream + odone_total, max_out - odone_total, &odone);
    assert(!err);
    pos += idone;
    odone_total += odone;
  }
  {
    size_t odone = 0;
    do {
      err = soxr_process(s, NULL, 0, NULL,
          out_stream + odone_total, max_out - odone_total, &odone);
      assert(!err);
      odone_total += odone;
    } while (odone > 0);
  }
  assert(odone_total == odone_one);

  for (i = 0; i < odone_one; ++i) {
    assert(out_stream[i] == out_oneshot[i]);
    if (i >= odone_one / 3 && i <= (2 * odone_one) / 3) {
      double expected = 0.75 * sin(2.0 * 3.14159265358979323846 * (double)i * f_sig / orate);
      assert(fabs((double)out_oneshot[i] - expected) < 5e-4);
    }
  }
  free(in);
  free(out_stream);
  free(out_oneshot);
  soxr_delete(s);
}

int main(void)
{
  size_t chunks[] = {1, 3, 4, 5, 17, 131, 513};
  double pairs[][2] = {
    {44100, 48000},
    {48000, 44100},
    {44100, 16000},
    {96000, 44100},
    {44100, 192000}
  };
  size_t pi, ci;
  for (pi = 0; pi < sizeof(pairs) / sizeof(pairs[0]); ++pi) {
    for (ci = 0; ci < sizeof(chunks) / sizeof(chunks[0]); ++ci) {
      check_case_f32(pairs[pi][0], pairs[pi][1], SOXR_HQ, chunks[ci]);
      check_case_f64(pairs[pi][0], pairs[pi][1], SOXR_VHQ, chunks[ci]);
    }
  }
  return 0;
}
