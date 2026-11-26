// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "DSPLIB_bufParams.h"
#include "DSPLIB_integerToBitField_priv.h"
#include <string.h>

int32_t DSPLIB_integerToBitField_getHandleSize(DSPLIB_integerToBitField_InitArgs *pKerInitArgs)
{
   int32_t privBufSize = sizeof(DSPLIB_integerToBitField_PrivArgs);
   return privBufSize;
}

static inline int32_t DSPLIB_integerToBitField_isSigned(uint32_t dataType)
{
   return (dataType == DSPLIB_INT8) || (dataType == DSPLIB_INT16) || (dataType == DSPLIB_INT32) ||
          (dataType == DSPLIB_INT64);
}

static inline int32_t DSPLIB_integerToBitField_isUnsigned(uint32_t dataType)
{
   return (dataType == DSPLIB_UINT8) || (dataType == DSPLIB_UINT16) || (dataType == DSPLIB_UINT32) ||
          (dataType == DSPLIB_UINT64);
}

DSPLIB_STATUS
DSPLIB_integerToBitField_init_checkParams(DSPLIB_kernelHandle                      handle,
                                          const DSPLIB_bufParams2D_t              *bufParamsIn,
                                          const DSPLIB_bufParams2D_t              *bufParamsOut,
                                          const DSPLIB_integerToBitField_InitArgs *pKerInitArgs)
{
   DSPLIB_STATUS status = DSPLIB_SUCCESS;

   DSPLIB_DEBUGPRINTFN(0, "Enter DSPLIB_integerToBitField_init_checkParams \n");

   if ((handle == NULL) || (bufParamsIn == NULL) || (bufParamsOut == NULL) || (pKerInitArgs == NULL)) {
      status = DSPLIB_ERR_NULL_POINTER;
   }
   else if (!DSPLIB_integerToBitField_isSigned(bufParamsIn->data_type) &&
            !DSPLIB_integerToBitField_isUnsigned(bufParamsIn->data_type)) {
      status = DSPLIB_ERR_INVALID_TYPE;
   }
   else if ((DSPLIB_integerToBitField_isSigned(bufParamsIn->data_type) && bufParamsOut->data_type != DSPLIB_INT8) ||
            (DSPLIB_integerToBitField_isUnsigned(bufParamsIn->data_type) && bufParamsOut->data_type != DSPLIB_UINT8)) {
      status = DSPLIB_ERR_INVALID_TYPE;
   }
   else if ((bufParamsIn->dim_x == 0) || (bufParamsIn->dim_y == 0) || (bufParamsIn->dim_y != bufParamsOut->dim_y)) {
      status = DSPLIB_ERR_INVALID_DIMENSION;
   }
   else if (bufParamsOut->dim_x < bufParamsIn->dim_x) {
      /* the output row must hold at least one bit per input integer, the upper limit depends on numBits,
       * which is validated against dim_x of the output buffer in DSPLIB_integerToBitField_set */
      status = DSPLIB_ERR_INVALID_DIMENSION;
   }
   else if ((bufParamsIn->stride_y < (int32_t) (bufParamsIn->dim_x * DSPLIB_sizeof(bufParamsIn->data_type))) ||
            (bufParamsOut->stride_y < (int32_t) (bufParamsOut->dim_x * DSPLIB_sizeof(bufParamsOut->data_type)))) {
      status = DSPLIB_ERR_INVALID_DIMENSION;
   }
   else {
      /* Nothing to do here */
   }

   return status;
}

DSPLIB_STATUS DSPLIB_integerToBitField_exec_checkParams(DSPLIB_kernelHandle handle,
                                                        const void *restrict pIn,
                                                        const void *restrict pOut)
{
   DSPLIB_STATUS status;

   DSPLIB_DEBUGPRINTFN(0, "Enter DSPLIB_integerToBitField_exec_checkParams \n");

   if ((handle == NULL) || (pIn == NULL) || (pOut == NULL)) {
      status = DSPLIB_ERR_NULL_POINTER;
   }
   else {
      status = DSPLIB_SUCCESS;
   }

   return status;
}

DSPLIB_STATUS DSPLIB_integerToBitField_init(DSPLIB_kernelHandle                      handle,
                                            DSPLIB_bufParams2D_t                    *bufParamsIn,
                                            DSPLIB_bufParams2D_t                    *bufParamsOut,
                                            const DSPLIB_integerToBitField_InitArgs *pKerInitArgs)
{
   DSPLIB_STATUS                      status       = DSPLIB_SUCCESS;
   DSPLIB_integerToBitField_PrivArgs *pKerPrivArgs = (DSPLIB_integerToBitField_PrivArgs *) handle;

   DSPLIB_DEBUGPRINTFN(0, "Enter DSPLIB_integerToBitField_init \n");

   pKerPrivArgs->dim_x            = bufParamsIn->dim_x;
   pKerPrivArgs->dim_y            = bufParamsIn->dim_y;
   pKerPrivArgs->dimOut_x         = bufParamsOut->dim_x;
   pKerPrivArgs->strideIn         = bufParamsIn->stride_y / DSPLIB_sizeof(bufParamsIn->data_type);
   pKerPrivArgs->strideOut        = bufParamsOut->stride_y / DSPLIB_sizeof(bufParamsOut->data_type);
   pKerPrivArgs->initArgs         = *pKerInitArgs;
   pKerPrivArgs->dataTypeIn       = bufParamsIn->data_type;
   pKerPrivArgs->execute          = NULL;
   pKerPrivArgs->setArgs.numBits  = 0U;
   pKerPrivArgs->setArgs.bitOrder = 0U;
   pKerPrivArgs->isSet            = 0U; /* DSPLIB_integerToBitField_set has to be called before exec */
   pKerPrivArgs->numIter          = 0U;

   if (pKerInitArgs->funcStyle == DSPLIB_FUNCTION_NATC) {
      switch (pKerPrivArgs->dataTypeIn) {
      case DSPLIB_UINT8:
         pKerPrivArgs->execute = DSPLIB_integerToBitField_exec_cn<uint8_t, uint8_t>;
         break;
      case DSPLIB_UINT16:
         pKerPrivArgs->execute = DSPLIB_integerToBitField_exec_cn<uint16_t, uint8_t>;
         break;
      case DSPLIB_UINT32:
         pKerPrivArgs->execute = DSPLIB_integerToBitField_exec_cn<uint32_t, uint8_t>;
         break;
      case DSPLIB_UINT64:
         pKerPrivArgs->execute = DSPLIB_integerToBitField_exec_cn<uint64_t, uint8_t>;
         break;
      case DSPLIB_INT8:
         pKerPrivArgs->execute = DSPLIB_integerToBitField_exec_cn<int8_t, int8_t>;
         break;
      case DSPLIB_INT16:
         pKerPrivArgs->execute = DSPLIB_integerToBitField_exec_cn<int16_t, int8_t>;
         break;
      case DSPLIB_INT32:
         pKerPrivArgs->execute = DSPLIB_integerToBitField_exec_cn<int32_t, int8_t>;
         break;
      case DSPLIB_INT64:
         pKerPrivArgs->execute = DSPLIB_integerToBitField_exec_cn<int64_t, int8_t>;
         break;
      default:
         status = DSPLIB_ERR_INVALID_TYPE;
         break;
      }
   }

   return status;
}

DSPLIB_STATUS DSPLIB_integerToBitField_set(DSPLIB_kernelHandle                     handle,
                                           const DSPLIB_integerToBitField_SetArgs *pKerSetArgs)
{
   DSPLIB_STATUS status = DSPLIB_SUCCESS;

   DSPLIB_DEBUGPRINTFN(0, "Enter DSPLIB_integerToBitField_set \n");

   DSPLIB_integerToBitField_PrivArgs *pKerPrivArgs = (DSPLIB_integerToBitField_PrivArgs *) handle;

   if ((handle == NULL) || (pKerSetArgs == NULL)) {
      status = DSPLIB_ERR_NULL_POINTER;
   }
   else if ((pKerSetArgs->numBits < 1U) || (pKerSetArgs->numBits > (8U * DSPLIB_sizeof(pKerPrivArgs->dataTypeIn))) ||
            (pKerSetArgs->bitOrder > (uint32_t) DSPLIB_INTEGERTOBITFIELD_LSB_FIRST)) {
      status = DSPLIB_ERR_INVALID_VALUE;
   }
   else if (pKerPrivArgs->dimOut_x < (pKerPrivArgs->dim_x * pKerSetArgs->numBits)) {
      /* the output buffer given to init cannot hold numBits bits for every input integer */
      status = DSPLIB_ERR_INVALID_DIMENSION;
   }
   else {
      const uint32_t numBits  = pKerSetArgs->numBits;
      const uint32_t bitOrder = pKerSetArgs->bitOrder;

      if (pKerPrivArgs->initArgs.funcStyle != DSPLIB_FUNCTION_NATC) {
         /* the execution variant depends on numBits: one output vector per group if the output of one integer
          * (numBits bytes) fits one output vector, else two output vectors per group */
         const uint32_t laneOut = (uint32_t) c7x::element_count_of<c7x::make_full_vector<uint8_t>::type>::value;
         const bool     twoVec  = (numBits > laneOut);
         pFxnDSPLIB_integerToBitField_exec execNew = NULL;

         /* regenerate the SE/SA templates and the byte control vectors; the handle is unchanged on failure */
         switch (pKerPrivArgs->dataTypeIn) {
         case DSPLIB_UINT8:
            status  = DSPLIB_integerToBitField_init_ci<uint8_t, uint8_t>(handle, numBits, bitOrder);
            execNew = twoVec ? DSPLIB_integerToBitField_exec_ci_2vec<uint8_t, uint8_t>
                             : DSPLIB_integerToBitField_exec_ci_1vec<uint8_t, uint8_t>;
            break;
         case DSPLIB_UINT16:
            status  = DSPLIB_integerToBitField_init_ci<uint16_t, uint8_t>(handle, numBits, bitOrder);
            execNew = twoVec ? DSPLIB_integerToBitField_exec_ci_2vec<uint16_t, uint8_t>
                             : DSPLIB_integerToBitField_exec_ci_1vec<uint16_t, uint8_t>;
            break;
         case DSPLIB_UINT32:
            status  = DSPLIB_integerToBitField_init_ci<uint32_t, uint8_t>(handle, numBits, bitOrder);
            execNew = twoVec ? DSPLIB_integerToBitField_exec_ci_2vec<uint32_t, uint8_t>
                             : DSPLIB_integerToBitField_exec_ci_1vec<uint32_t, uint8_t>;
            break;
         case DSPLIB_UINT64:
            status  = DSPLIB_integerToBitField_init_ci<uint64_t, uint8_t>(handle, numBits, bitOrder);
            execNew = twoVec ? DSPLIB_integerToBitField_exec_ci_2vec<uint64_t, uint8_t>
                             : DSPLIB_integerToBitField_exec_ci_1vec<uint64_t, uint8_t>;
            break;
         case DSPLIB_INT8:
            status  = DSPLIB_integerToBitField_init_ci<int8_t, int8_t>(handle, numBits, bitOrder);
            execNew = twoVec ? DSPLIB_integerToBitField_exec_ci_2vec<int8_t, int8_t>
                             : DSPLIB_integerToBitField_exec_ci_1vec<int8_t, int8_t>;
            break;
         case DSPLIB_INT16:
            status  = DSPLIB_integerToBitField_init_ci<int16_t, int8_t>(handle, numBits, bitOrder);
            execNew = twoVec ? DSPLIB_integerToBitField_exec_ci_2vec<int16_t, int8_t>
                             : DSPLIB_integerToBitField_exec_ci_1vec<int16_t, int8_t>;
            break;
         case DSPLIB_INT32:
            status  = DSPLIB_integerToBitField_init_ci<int32_t, int8_t>(handle, numBits, bitOrder);
            execNew = twoVec ? DSPLIB_integerToBitField_exec_ci_2vec<int32_t, int8_t>
                             : DSPLIB_integerToBitField_exec_ci_1vec<int32_t, int8_t>;
            break;
         case DSPLIB_INT64:
            status  = DSPLIB_integerToBitField_init_ci<int64_t, int8_t>(handle, numBits, bitOrder);
            execNew = twoVec ? DSPLIB_integerToBitField_exec_ci_2vec<int64_t, int8_t>
                             : DSPLIB_integerToBitField_exec_ci_1vec<int64_t, int8_t>;
            break;
         default:
            status = DSPLIB_ERR_INVALID_TYPE;
            break;
         }

         if (status == DSPLIB_SUCCESS) {
            pKerPrivArgs->execute = execNew;
         }
      }
      if ((status == DSPLIB_SUCCESS) && (pKerPrivArgs->initArgs.funcStyle == DSPLIB_FUNCTION_NATC)) {
         uint32_t groupSize;
         uint32_t numGroups;

         /* C7x: numIter is set by init_ci; natural C: compute it here for DSPLIB_integerToBitField_perfEst */
         DSPLIB_integerToBitField_geometry(pKerPrivArgs->dim_x, numBits, DSPLIB_sizeof(pKerPrivArgs->dataTypeIn),
                                           &groupSize, &numGroups);
         pKerPrivArgs->numIter = pKerPrivArgs->dim_y * numGroups;
      }

      if (status == DSPLIB_SUCCESS) {
         pKerPrivArgs->setArgs.numBits  = numBits;
         pKerPrivArgs->setArgs.bitOrder = bitOrder;
         pKerPrivArgs->isSet            = 1U;
      }
   }

   return status;
}

DSPLIB_STATUS DSPLIB_integerToBitField_get(DSPLIB_kernelHandle handle, DSPLIB_integerToBitField_SetArgs *pKerSetArgs)
{
   DSPLIB_STATUS status = DSPLIB_SUCCESS;

   if ((handle == NULL) || (pKerSetArgs == NULL)) {
      status = DSPLIB_ERR_NULL_POINTER;
   }
   else {
      DSPLIB_integerToBitField_PrivArgs *pKerPrivArgs = (DSPLIB_integerToBitField_PrivArgs *) handle;

      if (pKerPrivArgs->isSet == 0U) {
         status = DSPLIB_ERR_FAILURE;
      }
      else {
         pKerSetArgs->numBits  = pKerPrivArgs->setArgs.numBits;
         pKerSetArgs->bitOrder = pKerPrivArgs->setArgs.bitOrder;
      }
   }

   return status;
}

DSPLIB_STATUS DSPLIB_integerToBitField_exec(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut)
{
   DSPLIB_STATUS status;

   DSPLIB_DEBUGPRINTFN(0, "Enter DSPLIB_integerToBitField_exec \n");

   DSPLIB_integerToBitField_PrivArgs *pKerPrivArgs = (DSPLIB_integerToBitField_PrivArgs *) handle;

   if ((pKerPrivArgs->execute == NULL) || (pKerPrivArgs->isSet == 0U)) {
      /* DSPLIB_integerToBitField_init or DSPLIB_integerToBitField_set has not been called successfully */
      status = DSPLIB_ERR_FAILURE;
   }
   else {
      status = pKerPrivArgs->execute(handle, pIn, pOut);
   }

   return status;
}
