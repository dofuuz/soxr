/* SoX Resampler Library      Copyright (c) 2007-18 robs@users.sourceforge.net
 * Licence for this file: LGPL v2.1                  See LICENCE for details. */

/* Regression test: vr32 instances must apply their own I/O scale independently
 * rather than sharing the first instance's scale via static coefficient tables. */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <soxr.h>

static float steady_dc_f32(double irate, double orate, soxr_io_spec_t const * io,
                           void const * in, size_t ilen)
{
  soxr_error_t err = 0;
  soxr_quality_spec_t q = soxr_quality_spec(SOXR_HQ, SOXR_VR);
  soxr_t s = soxr_create(irate, orate, 1, &err, io, &q, NULL);
  float out[2048];
  size_t idone = 0, odone = 0;
  assert(s && !err);
  err = soxr_process(s, in, ilen, &idone, out, 2048, &odone);
  assert(!err && odone > 100);
  soxr_delete(s);
  /* Return steady-state sample well past filter startup transient. */
  return out[odone - 16];
}

int main(void)
{
  float fin[512];
  int16_t s16in[512];
  size_t i;
  for (i = 0; i < 512; ++i) {
    fin[i] = 0.5f;
    s16in[i] = 16384; /* +0.5 full scale */
  }

  /* 1. First instance: FLOAT32 -> FLOAT32, scale=1.0 (upsample path: poly_fir_u). */
  {
    soxr_io_spec_t io = soxr_io_spec(SOXR_FLOAT32_I, SOXR_FLOAT32_I);
    float y = steady_dc_f32(1.0, 2.0, &io, fin, 512);
    assert(fabsf(y - 0.5f) < 0.01f);
  }

  /* 2. Second instance: INT16 -> FLOAT32 (mult = 1/32768), upsample path. */
  {
    soxr_io_spec_t io = soxr_io_spec(SOXR_INT16_I, SOXR_FLOAT32_I);
    float y = steady_dc_f32(1.0, 2.0, &io, s16in, 512);
    assert(fabsf(y - 0.5f) < 0.01f);
  }

  /* 3. Third instance: INT16 -> FLOAT32, downsample path (poly_fir_d + half_iir). */
  {
    soxr_io_spec_t io = soxr_io_spec(SOXR_INT16_I, SOXR_FLOAT32_I);
    float y = steady_dc_f32(2.0, 1.0, &io, s16in, 512);
    assert(fabsf(y - 0.5f) < 0.01f);
  }

  /* 4. Custom io_spec.scale = 0.25 on both upsample and downsample paths. */
  {
    soxr_io_spec_t io = soxr_io_spec(SOXR_FLOAT32_I, SOXR_FLOAT32_I);
    io.scale = 0.25;
    float yu = steady_dc_f32(1.0, 2.0, &io, fin, 512);
    float yd = steady_dc_f32(2.0, 1.0, &io, fin, 512);
    assert(fabsf(yu - 0.125f) < 0.01f);
    assert(fabsf(yd - 0.125f) < 0.01f);
  }

  return 0;
}
