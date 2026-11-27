// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "DSPLIB_integerToBitField_priv.h"
#include <cstdint>

template <typename dataTypeIn, typename dataTypeOut>
DSPLIB_STATUS DSPLIB_integerToBitField_exec_cn(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut)
{
   DSPLIB_STATUS                      status       = DSPLIB_SUCCESS;
   DSPLIB_integerToBitField_PrivArgs *pKerPrivArgs = (DSPLIB_integerToBitField_PrivArgs *) handle;

   DSPLIB_DEBUGPRINTFN(0, "%s\n", "Enter DSPLIB_integerToBitField_exec_cn");

   dataTypeIn *restrict pInLocal   = (dataTypeIn *) pIn;
   dataTypeOut *restrict pOutLocal = (dataTypeOut *) pOut;

   uint32_t dim_x     = pKerPrivArgs->dim_x;
   uint32_t dim_y     = pKerPrivArgs->dim_y;
   int32_t  strideIn  = pKerPrivArgs->strideIn;
   int32_t  strideOut = pKerPrivArgs->strideOut;
   uint32_t numBits   = pKerPrivArgs->initArgs.numBits;
   uint32_t bitOrder  = pKerPrivArgs->initArgs.bitOrder;

   for (uint32_t m = 0; m < dim_y; m++) {
      for (uint32_t n = 0; n < dim_x; n++) {
         /* Casting to uint64_t gives the two's complement bit pattern also for negative values */
         uint64_t value = (uint64_t) pInLocal[(int32_t) m * strideIn + (int32_t) n];
         for (uint32_t k = 0; k < numBits; k++) {
            uint32_t bitPos = (bitOrder == DSPLIB_INTEGERTOBITFIELD_MSB_FIRST) ? (numBits - 1U - k) : k;
            pOutLocal[(int32_t) m * strideOut + (int32_t) (n * numBits + k)] = (dataTypeOut) ((value >> bitPos) & 1U);
         }
      }
   }

   return status;
}

template DSPLIB_STATUS
DSPLIB_integerToBitField_exec_cn<uint8_t, uint8_t>(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_cn<uint16_t, uint8_t>(DSPLIB_kernelHandle handle,
                                                                           void *restrict pIn,
                                                                           void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_cn<uint32_t, uint8_t>(DSPLIB_kernelHandle handle,
                                                                           void *restrict pIn,
                                                                           void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_cn<uint64_t, uint8_t>(DSPLIB_kernelHandle handle,
                                                                           void *restrict pIn,
                                                                           void *restrict pOut);
template DSPLIB_STATUS
DSPLIB_integerToBitField_exec_cn<int8_t, int8_t>(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut);
template DSPLIB_STATUS
DSPLIB_integerToBitField_exec_cn<int16_t, int8_t>(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut);
template DSPLIB_STATUS
DSPLIB_integerToBitField_exec_cn<int32_t, int8_t>(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut);
template DSPLIB_STATUS
DSPLIB_integerToBitField_exec_cn<int64_t, int8_t>(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut);
