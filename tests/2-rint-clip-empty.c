/* SoX Resampler Library      Copyright (c) 2007-18 robs@users.sourceforge.net
 * Licence for this file: LGPL v2.1                  See LICENCE for details. */

/* Regression test: multi-channel INT16/INT32 interleave with 0 output samples
 * must not wrap pointer arithmetic via stride * (n - 1). */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <soxr.h>

static void run_empty_and_flush(soxr_datatype_t dtype, unsigned long flags)
{
  soxr_error_t err = 0;
  soxr_io_spec_t io = soxr_io_spec(dtype, dtype);
  soxr_t s;
  int32_t in[32 * 2] = {0}, out[128 * 2] = {0};
  size_t idone = 0, odone = 99;
  io.flags = flags;
  s = soxr_create(48000, 16000, 2, &err, &io, NULL, NULL);
  assert(s && !err);

  /* Small input chunk produces 0 output samples (within filter delay),
   * exercising LSX_RINT_CLIP_2 with n == 0. */
  err = soxr_process(s, in, 16, &idone, out, 64, &odone);
  assert(!err && idone == 16 && odone == 0);

  /* Flush produces non-zero samples and exercises n > 0 advancement too. */
  err = soxr_process(s, NULL, 0, NULL, out, 128, &odone);
  assert(!err && odone > 0);
  soxr_delete(s);
}

int main(void)
{
  run_empty_and_flush(SOXR_INT16_I, 0);
  run_empty_and_flush(SOXR_INT16_I, SOXR_NO_DITHER);
  run_empty_and_flush(SOXR_INT32_I, 0);
  return 0;
}
