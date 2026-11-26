// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "dsplib.h"
#include <stdint.h>

#define CHANNELS (2)
#define SAMPLES (4)
#define NUM_BITS (4)
/******************************************************************************/
/*                                                                            */
/* main                                                                       */
/*                                                                            */
/******************************************************************************/

int main(void)
{
   // Input integers (CHANNELS x SAMPLES), unsigned 8-bit
   uint8_t pIn[CHANNELS * SAMPLES] = {5, 9, 15, 0, 3, 12, 7, 1};

   // Output bits (CHANNELS x SAMPLES * NUM_BITS), one row per channel
   uint8_t pOut[CHANNELS * SAMPLES * NUM_BITS] = {0};

   // handles and struct for call to kernel
   DSPLIB_STATUS                     status;
   DSPLIB_integerToBitField_InitArgs kerInitArgs;
   DSPLIB_integerToBitField_SetArgs  kerSetArgs;
   int32_t                           handleSize = DSPLIB_integerToBitField_getHandleSize(&kerInitArgs);
   DSPLIB_kernelHandle               handle     = malloc(handleSize);

   DSPLIB_bufParams2D_t bufParamsIn, bufParamsOut;

   // fill in input and output buffer parameters
   bufParamsIn.data_type = DSPLIB_UINT8;
   bufParamsIn.dim_x     = SAMPLES;
   bufParamsIn.dim_y     = CHANNELS;
   bufParamsIn.stride_y  = SAMPLES * sizeof(uint8_t);

   bufParamsOut.data_type = DSPLIB_UINT8;
   bufParamsOut.dim_x     = SAMPLES * NUM_BITS;
   bufParamsOut.dim_y     = CHANNELS;
   bufParamsOut.stride_y  = SAMPLES * NUM_BITS * sizeof(uint8_t);

   kerInitArgs.funcStyle = DSPLIB_FUNCTION_OPTIMIZED;

   // numBits and bitOrder are runtime parameters, set after init (and can be changed again before any exec)
   kerSetArgs.numBits  = NUM_BITS;
   kerSetArgs.bitOrder = DSPLIB_INTEGERTOBITFIELD_MSB_FIRST;

   // check params of init
   status = DSPLIB_integerToBitField_init_checkParams(handle, &bufParamsIn, &bufParamsOut, &kerInitArgs);

   // init
   if (status == DSPLIB_SUCCESS)
      status = DSPLIB_integerToBitField_init(handle, &bufParamsIn, &bufParamsOut, &kerInitArgs);

   // set runtime parameters
   if (status == DSPLIB_SUCCESS)
      status = DSPLIB_integerToBitField_set(handle, &kerSetArgs);

   // exec checkparams
   if (status == DSPLIB_SUCCESS)
      status = DSPLIB_integerToBitField_exec_checkParams(handle, pIn, pOut);

   // exec
   if (status == DSPLIB_SUCCESS)
      status = DSPLIB_integerToBitField_exec(handle, pIn, pOut);

   // print results
   printf("status = %d\n", (int) status);
   printf("---------------------------------\n");
   printf("|            Input              |\n");
   printf("---------------------------------\n");
   for (size_t i = 0; i < CHANNELS; i++) {
      for (size_t j = 0; j < SAMPLES; j++) {
         printf("%3d  ", pIn[i * SAMPLES + j]);
      }
      printf("\n");
   }

   printf("---------------------------------\n");
   printf("|   Output bits (MSB first)     |\n");
   printf("---------------------------------\n");
   for (size_t i = 0; i < CHANNELS; i++) {
      for (size_t j = 0; j < SAMPLES; j++) {
         for (size_t k = 0; k < NUM_BITS; k++) {
            printf("%d", pOut[i * SAMPLES * NUM_BITS + j * NUM_BITS + k]);
         }
         printf(" ");
      }
      printf("\n");
   }

   free(handle);
   return 0;
}
