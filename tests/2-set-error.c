/* SoX Resampler Library      Copyright (c) 2007-18 robs@users.sourceforge.net
 * Licence for this file: LGPL v2.1                  See LICENCE for details. */

/* Regression test for soxr_set_error() sticky-error logic and LSR error propagation. */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stddef.h>
#include <string.h>
#include <soxr.h>
#ifdef TEST_LSR
#include <soxr-lsr.h>
#endif

int main(void)
{
  soxr_error_t err = 0;
  soxr_t s = soxr_create(48000, 16000, 1, &err, NULL, NULL, NULL);
  assert(s && !err);

  /* Null handle must report error. */
  assert(soxr_set_error(NULL, "err") != NULL);

  /* Clearing when no error is set is a no-op returning 0. */
  assert(soxr_set_error(s, NULL) == NULL);
  assert(soxr_error(s) == NULL);

  /* Setting the first error must store it and return 0. */
  assert(soxr_set_error(s, "first error") == NULL);
  assert(soxr_error(s) != NULL);
  assert(strcmp(soxr_error(s), "first error") == 0);

  /* Re-setting the same error pointer returns 0 and preserves it. */
  assert(soxr_set_error(s, soxr_error(s)) == NULL);
  assert(strcmp(soxr_error(s), "first error") == 0);

  /* Attempting to overwrite or clear a sticky error returns the existing error. */
  assert(strcmp(soxr_set_error(s, "second error"), "first error") == 0);
  assert(strcmp(soxr_error(s), "first error") == 0);
  assert(strcmp(soxr_set_error(s, NULL), "first error") == 0);
  assert(strcmp(soxr_error(s), "first error") == 0);
  soxr_delete(s);

  /* Deferred-init workflow documented in soxr.h: failed ratio must stick and block process. */
  s = soxr_create(0, 0, 1, &err, NULL, NULL, NULL);
  assert(s && !err);
  assert(soxr_set_error(s, soxr_set_io_ratio(s, -1.0, 0)) == NULL);
  assert(soxr_error(s) != NULL);
  {
    float in[16] = {0}, out[16] = {0};
    size_t idone = 99, odone = 99;
    err = soxr_process(s, in, 16, &idone, out, 16, &odone);
    assert(err != NULL);
    assert(idone == 0 && odone == 0);
  }
  soxr_delete(s);

#ifdef TEST_LSR
  /* LSR wrapper: invalid ratio must return non-zero error instead of crashing. */
  {
    int lsr_err = 0;
    SRC_STATE * st = src_new(SRC_SINC_FASTEST, 1, &lsr_err);
    float in[16] = {0}, out[16] = {0};
    SRC_DATA data;
    assert(st && !lsr_err);
    memset(&data, 0, sizeof(data));
    data.data_in = in;
    data.data_out = out;
    data.input_frames = 16;
    data.output_frames = 16;
    data.src_ratio = -1.0;
    assert(src_process(st, &data) != 0);
    assert(src_error(st) != 0);
    src_delete(st);
  }

  /* LSR wrapper: changing ratio on constant-rate resampler must report error. */
  {
    int lsr_err = 0;
    SRC_STATE * st = src_new(SRC_SINC_FASTEST, 1, &lsr_err);
    float in[64] = {0}, out[64] = {0};
    SRC_DATA data;
    assert(st && !lsr_err);
    memset(&data, 0, sizeof(data));
    data.data_in = in;
    data.data_out = out;
    data.input_frames = 64;
    data.output_frames = 64;
    data.src_ratio = 2.0;
    assert(src_process(st, &data) == 0);
    data.src_ratio = 0.5;
    assert(src_process(st, &data) != 0);
    assert(src_error(st) != 0);
    src_delete(st);
  }
#endif

  return 0;
}
