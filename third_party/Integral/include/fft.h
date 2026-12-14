/*
 * File: fft.h
 *
 * MATLAB Coder version            : 4.3
 * C/C++ source code generated on  : 06-Mar-2025 21:25:42
 */

#ifndef FFT_H
#define FFT_H

/* Include Files */
#include <stddef.h>
#include <stdlib.h>
#include "rtwtypes.h"
#include "IntegralC_types.h"

/* Function Declarations */
extern void b_fft(const emxArray_creal_T *x, int n, emxArray_creal_T *y);
extern void fft(const emxArray_real_T *x, int n, emxArray_creal_T *y);

#endif

/*
 * File trailer for fft.h
 *
 * [EOF]
 */
