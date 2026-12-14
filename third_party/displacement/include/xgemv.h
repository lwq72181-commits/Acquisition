/*
 * File: xgemv.h
 *
 * MATLAB Coder version            : 4.3
 * C/C++ source code generated on  : 12-Nov-2025 13:47:53
 */

#ifndef XGEMV_H
#define XGEMV_H

/* Include Files */
#include <stddef.h>
#include <stdlib.h>
#include "rtwtypes.h"
#include "displacement_types.h"

/* Function Declarations */
extern void xgemv(int m, int n, const emxArray_real_T *A, int ia0, int lda,
                  const emxArray_real_T *x, int ix0, double y[2]);

#endif

/*
 * File trailer for xgemv.h
 *
 * [EOF]
 */
