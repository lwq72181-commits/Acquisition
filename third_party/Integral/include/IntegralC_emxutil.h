/*
 * File: IntegralC_emxutil.h
 *
 * MATLAB Coder version            : 4.3
 * C/C++ source code generated on  : 06-Mar-2025 21:25:42
 */

#ifndef INTEGRALC_EMXUTIL_H
#define INTEGRALC_EMXUTIL_H

/* Include Files */
#include <stddef.h>
#include <stdlib.h>
#include "rtwtypes.h"
#include "IntegralC_types.h"

/* Function Declarations */
extern void emxEnsureCapacity_creal_T(emxArray_creal_T *emxArray, int oldNumel);
extern void emxEnsureCapacity_real_T(emxArray_real_T *emxArray, int oldNumel);
extern void emxFree_creal_T(emxArray_creal_T **pEmxArray);
extern void emxFree_real_T(emxArray_real_T **pEmxArray);
extern void emxInit_creal_T(emxArray_creal_T **pEmxArray, int numDimensions);
extern void emxInit_real_T(emxArray_real_T **pEmxArray, int numDimensions);

#endif

/*
 * File trailer for IntegralC_emxutil.h
 *
 * [EOF]
 */
