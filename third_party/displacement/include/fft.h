/*
 * File: fft.h
 *
 * MATLAB Coder version            : 4.3
 * C/C++ source code generated on  : 12-Nov-2025 13:47:53
 */

#ifndef FFT_H
#define FFT_H

/* Include Files */
#include <stddef.h>
#include <stdlib.h>
#include "rtwtypes.h"
#include "displacement_types.h"

/* Function Declarations */
extern void fft(const emxArray_real_T *x, int n, emxArray_creal_T *y);
extern void get_algo_sizes(int n1, boolean_T useRadix2, int *N2blue, int *nRows);
extern void r2br_r2dit_trig_impl(const emxArray_creal_T *x, int unsigned_nRows,
  const emxArray_real_T *costab, const emxArray_real_T *sintab, emxArray_creal_T
  *y);

#endif

/*
 * File trailer for fft.h
 *
 * [EOF]
 */
