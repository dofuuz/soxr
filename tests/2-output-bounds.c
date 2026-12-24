/* SoX Resampler Library      Copyright (c) 2007-18 robs@users.sourceforge.net
 * Licence for this file: LGPL v2.1                  See LICENCE for details. */

/* Regression test: interleaved small output buffers and NULL/zero-length output
 * must not be dereferenced as split channel pointer arrays. */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <soxr.h>

int main(void)
{
  soxr_error_t err = 0;

  /* 1. Interleaved 1-sample INT16 output buffer (2 bytes < sizeof(void *)). */
  {
    soxr_io_spec_t io = soxr_io_spec(SOXR_INT16_I, SOXR_INT16_I);
    soxr_t s = soxr_create(48000, 16000, 1, &err, &io, NULL, NULL);
    int16_t * in = calloc(32, sizeof(int16_t));
    int16_t * out = calloc(1, sizeof(int16_t));
    size_t idone = 0, odone = 0;
    assert(s && !err && in && out);
    err = soxr_process(s, in, 32, &idone, out, 1, &odone);
    assert(!err);
    assert(odone <= 1);
    free(in);
    free(out);
    soxr_delete(s);
  }

  /* 2. Interleaved 8-channel 1-sample INT16 buffer (16 bytes < 8 * sizeof(void *)). */
  {
    soxr_io_spec_t io = soxr_io_spec(SOXR_INT16_I, SOXR_INT16_I);
    soxr_runtime_spec_t rt = soxr_runtime_spec(0); /* exercises OpenMP path if enabled */
    soxr_t s = soxr_create(48000, 16000, 8, &err, &io, NULL, &rt);
    int16_t * in = calloc(32 * 8, sizeof(int16_t));
    int16_t * out = calloc(1 * 8, sizeof(int16_t));
    size_t idone = 0, odone = 0;
    assert(s && !err && in && out);
    err = soxr_process(s, in, 32, &idone, out, 1, &odone);
    assert(!err);
    assert(odone <= 1);
    free(in);
    free(out);
    soxr_delete(s);
  }

  /* 3. Interleaved soxr_process() and soxr_output() with out=NULL, olen=0. */
  {
    soxr_t s = soxr_create(48000, 16000, 2, &err, NULL, NULL, NULL);
    float in[32] = {0};
    size_t idone = 0, odone = 99;
    assert(s && !err);
    err = soxr_process(s, in, 16, &idone, NULL, 0, &odone);
    assert(!err);
    assert(odone == 0);
    assert(soxr_output(s, NULL, 0) == 0);
    assert(!soxr_error(s));
    soxr_delete(s);
  }

  /* 4. Split-channel soxr_process() with out=NULL, olen=0, and out=NULL, olen>0 error. */
  {
    soxr_io_spec_t io = soxr_io_spec(SOXR_FLOAT32_S, SOXR_FLOAT32_S);
    soxr_t s = soxr_create(48000, 16000, 2, &err, &io, NULL, NULL);
    float ch0[16] = {0}, ch1[16] = {0};
    float const * in[2] = {ch0, ch1};
    size_t idone = 0, odone = 99;
    assert(s && !err);
    err = soxr_process(s, in, 16, &idone, NULL, 0, &odone);
    assert(!err);
    assert(odone == 0);
    err = soxr_process(s, in, 16, &idone, NULL, 4, &odone);
    assert(err != NULL);
    soxr_delete(s);
  }

  return 0;
}
