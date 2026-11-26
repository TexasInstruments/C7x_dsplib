// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "DSPLIB_integerToBitField_priv.h"

void DSPLIB_integerToBitField_perfEst(DSPLIB_kernelHandle handle, uint64_t *archCycles, uint64_t *estCycles)
{
   DSPLIB_integerToBitField_PrivArgs *pKerPrivArgs = (DSPLIB_integerToBitField_PrivArgs *) handle;

   uint64_t integerToBitFieldStartupCycles  = 30; /* SE/SA open, control-vector loads */
   uint64_t integerToBitFieldTeardownCycles = 4;  /* SE/SA close */
   uint64_t integerToBitFieldOperationCycles;
   uint64_t integerToBitFieldOverheadCycles;

   uint32_t laneOut     = (uint32_t) c7x::element_count_of<c7x::make_full_vector<uint8_t>::type>::value;
   uint64_t ii          = (pKerPrivArgs->setArgs.numBits > laneOut) ? 2U : 1U;
   uint64_t pipeStages  = (ii == 2U) ? 4U : 7U;
   uint64_t numIter     = (uint64_t) pKerPrivArgs->numIter;

   integerToBitFieldOperationCycles = (numIter + pipeStages - 1U) * ii;
   integerToBitFieldOverheadCycles  = integerToBitFieldStartupCycles + integerToBitFieldTeardownCycles;

   *archCycles = integerToBitFieldOperationCycles;
   *estCycles  = integerToBitFieldOperationCycles + integerToBitFieldOverheadCycles;
}

void DSPLIB_integerToBitField_geometry(uint32_t  dimX,
                                       uint32_t  numBits,
                                       uint32_t  eleBytes,
                                       uint32_t *groupSize,
                                       uint32_t *numGroups)
{
   typedef c7x::make_full_vector<uint8_t>::type vecOut;
   uint32_t laneOut = (uint32_t) c7x::element_count_of<vecOut>::value; /* output bytes per vector */
   uint32_t laneIn  = laneOut / eleBytes;                              /* integers per SE vector */
   uint32_t grp;

   if (numBits <= laneOut) {
      grp = laneOut / numBits;
      grp = (grp < laneIn) ? grp : laneIn;
   }
   else {
      grp = 1U;
   }

   *groupSize = grp;
   *numGroups = (dimX + grp - 1U) / grp;
}

template <typename dataTypeIn, typename dataTypeOut>
DSPLIB_STATUS DSPLIB_integerToBitField_init_ci(DSPLIB_kernelHandle handle, uint32_t numBits, uint32_t bitOrder)
{
   DSPLIB_STATUS                      status       = DSPLIB_SUCCESS;
   DSPLIB_integerToBitField_PrivArgs *pKerPrivArgs = (DSPLIB_integerToBitField_PrivArgs *) handle;

   DSPLIB_DEBUGPRINTFN(0, "%s\n", "Enter DSPLIB_integerToBitField_init_ci");

   typedef typename c7x::make_full_vector<dataTypeIn>::type  vecIn;
   typedef typename c7x::make_full_vector<dataTypeOut>::type vecOut;

   uint8_t *pBlock = pKerPrivArgs->bufPblock;

   uint32_t laneOut  = (uint32_t) c7x::element_count_of<vecOut>::value; /* output bytes per vector */
   uint32_t eleBytes = (uint32_t) sizeof(dataTypeIn);

   uint32_t dimX      = pKerPrivArgs->dim_x;
   uint32_t dimY      = pKerPrivArgs->dim_y;
   int32_t  strideIn  = pKerPrivArgs->strideIn;  /* elements */
   int32_t  strideOut = pKerPrivArgs->strideOut; /* elements (= bytes, output is 8-bit) */

   uint32_t groupSize;
   uint32_t numGroups;

   if (laneOut > (uint32_t) SE_PARAM_SIZE) {
      /* control vectors do not fit the pBlock layout (not reachable on 256/512-bit devices) */
      status = DSPLIB_ERR_FAILURE;
   }
   else {
      DSPLIB_integerToBitField_geometry(dimX, numBits, eleBytes, &groupSize, &numGroups);

      /* ------------------------------------------------------------------ */
      /* Byte control vectors: identical for every group                     */
      /* ------------------------------------------------------------------ */
      uint32_t groupOutBytes = groupSize * numBits;

      const uint32_t numVec = (numBits > laneOut) ? 2U : 1U; /* output vectors per group */

      for (uint32_t v = 0; v < numVec; v++) {
         uint8_t *pCtrl =
             pBlock + ((v == 0U) ? DSPLIB_INTEGERTOBITFIELD_CTRL0_OFFSET : DSPLIB_INTEGERTOBITFIELD_CTRL1_OFFSET);
         uint8_t *pMask =
             pBlock + ((v == 0U) ? DSPLIB_INTEGERTOBITFIELD_MASK0_OFFSET : DSPLIB_INTEGERTOBITFIELD_MASK1_OFFSET);

         for (uint32_t j = 0; j < (uint32_t) SE_PARAM_SIZE; j++) {
            uint32_t p    = v * laneOut + j; /* output byte position inside the group */
            uint8_t  ctrl = 0U;
            uint8_t  mask = 0U;

            if ((j < laneOut) && (p < groupOutBytes)) {
               uint32_t i      = p / numBits;
               uint32_t k      = p % numBits;
               uint32_t bitPos = (bitOrder == (uint32_t) DSPLIB_INTEGERTOBITFIELD_MSB_FIRST) ? (numBits - 1U - k) : k;

               ctrl = (uint8_t) (i * eleBytes + (bitPos >> 3));
               mask = (uint8_t) (1U << (bitPos & 7U));
            }
            pCtrl[j] = ctrl;
            pMask[j] = mask;
         }
      }

      /* ------------------------------------------------------------------ */
      /* SE0: one group of groupSize integers per vector                     */
      /* ------------------------------------------------------------------ */
      __SE_TEMPLATE_v1 se0Params = __gen_SE_TEMPLATE_v1();

      se0Params.ELETYPE       = c7x::se_eletype<vecIn>::value;
      se0Params.VECLEN        = c7x::se_veclen<vecIn>::value;
      se0Params.DIMFMT        = __SE_DIMFMT_3D;
      se0Params.ICNT0         = groupSize; /* integers per group (partial vector, rest zero) */
      se0Params.ICNT1         = numGroups; /* groups per row */
      se0Params.DIM1          = (int32_t) groupSize;
      se0Params.ICNT2         = dimY; /* rows */
      se0Params.DIM2          = strideIn;
      se0Params.DECDIM1       = __SE_DECDIM_DIM1; /* last group of a row: zero lanes past dim_x */
      se0Params.DECDIM1_WIDTH = dimX;

      /* ------------------------------------------------------------------ */
      /* SA0: groupSize * numBits output bytes per group                     */
      /* ------------------------------------------------------------------ */
      __SA_TEMPLATE_v1 sa0Params = __gen_SA_TEMPLATE_v1();

      sa0Params.VECLEN        = c7x::sa_veclen<vecOut>::value;
      sa0Params.DIMFMT        = __SA_DIMFMT_3D;
      sa0Params.ICNT0         = groupOutBytes; /* <= numVec * laneOut; split over numVec SA advances */
      sa0Params.ICNT1         = numGroups;
      sa0Params.DIM1          = (int32_t) groupOutBytes;
      sa0Params.ICNT2         = dimY;
      sa0Params.DIM2          = strideOut;
      sa0Params.DECDIM1       = __SA_DECDIM_DIM1; /* last group of a row: mask bytes past dim_x * numBits */
      sa0Params.DECDIM1_WIDTH = dimX * numBits;

      *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_SE0_PARAM_OFFSET) = se0Params;
      *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_SA0_PARAM_OFFSET) = sa0Params;

      pKerPrivArgs->numIter = dimY * numGroups;
   }

   return status;
}

template DSPLIB_STATUS
DSPLIB_integerToBitField_init_ci<uint8_t, uint8_t>(DSPLIB_kernelHandle handle, uint32_t numBits, uint32_t bitOrder);
template DSPLIB_STATUS
DSPLIB_integerToBitField_init_ci<uint16_t, uint8_t>(DSPLIB_kernelHandle handle, uint32_t numBits, uint32_t bitOrder);
template DSPLIB_STATUS
DSPLIB_integerToBitField_init_ci<uint32_t, uint8_t>(DSPLIB_kernelHandle handle, uint32_t numBits, uint32_t bitOrder);
template DSPLIB_STATUS
DSPLIB_integerToBitField_init_ci<uint64_t, uint8_t>(DSPLIB_kernelHandle handle, uint32_t numBits, uint32_t bitOrder);
template DSPLIB_STATUS
DSPLIB_integerToBitField_init_ci<int8_t, int8_t>(DSPLIB_kernelHandle handle, uint32_t numBits, uint32_t bitOrder);
template DSPLIB_STATUS
DSPLIB_integerToBitField_init_ci<int16_t, int8_t>(DSPLIB_kernelHandle handle, uint32_t numBits, uint32_t bitOrder);
template DSPLIB_STATUS
DSPLIB_integerToBitField_init_ci<int32_t, int8_t>(DSPLIB_kernelHandle handle, uint32_t numBits, uint32_t bitOrder);
template DSPLIB_STATUS
DSPLIB_integerToBitField_init_ci<int64_t, int8_t>(DSPLIB_kernelHandle handle, uint32_t numBits, uint32_t bitOrder);

template <typename dataTypeIn, typename dataTypeOut>
DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_1vec(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut)
{
   DSPLIB_integerToBitField_PrivArgs *pKerPrivArgs = (DSPLIB_integerToBitField_PrivArgs *) handle;

   DSPLIB_DEBUGPRINTFN(0, "%s\n", "Enter DSPLIB_integerToBitField_exec_ci_1vec");

   typedef typename c7x::make_full_vector<dataTypeIn>::type  vecIn;
   typedef typename c7x::make_full_vector<dataTypeOut>::type vecOut;
   typedef typename c7x::make_full_vector<uint8_t>::type     vecU8; /* permute/mask arithmetic is unsigned */

   uint8_t *pBlock = pKerPrivArgs->bufPblock;

   __SE_TEMPLATE_v1 se0Params = *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_SE0_PARAM_OFFSET);
   __SA_TEMPLATE_v1 sa0Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_SA0_PARAM_OFFSET);

   /* loop-invariant byte control vectors */
   vecU8  ctrl0 = *(vecU8 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_CTRL0_OFFSET);
   vecU8  mask0 = *(vecU8 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_MASK0_OFFSET);
   vecU8  ones  = (vecU8) 1;

   dataTypeIn *restrict pInLocal   = (dataTypeIn *) pIn;
   dataTypeOut *restrict pOutLocal = (dataTypeOut *) pOut;

   int32_t numIter = (int32_t) pKerPrivArgs->numIter;

   __SE0_OPEN(pInLocal, se0Params);
   __SA0_OPEN(sa0Params);

   /* one output vector per group: ~1 cycle per group */
#pragma MUST_ITERATE(1, , 1)
   for (int32_t iter = 0; iter < numIter; iter++) {
      vecIn  vIn   = c7x::strm_eng<0, vecIn>::get_adv();
      vecU8  vByte = c7x::reinterpret<vecU8>(vIn);

      vecU8  vSel = __permute(ctrl0, vByte);   /* byte holding each lane's bit */
      vecU8  vBit = __min(vSel & mask0, ones); /* {0, mask} -> {0, 1}         */

      __vpred pred = c7x::strm_agen<0, vecOut>::get_vpred();
      vecOut *addr = c7x::strm_agen<0, vecOut>::get_adv(pOutLocal);
      __vstore_pred(pred, addr, c7x::reinterpret<vecOut>(vBit));
   }

   __SE0_CLOSE();
   __SA0_CLOSE();

   return DSPLIB_SUCCESS;
}

template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_1vec<uint8_t, uint8_t>(DSPLIB_kernelHandle handle,
                                                                               void *restrict pIn,
                                                                               void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_1vec<uint16_t, uint8_t>(DSPLIB_kernelHandle handle,
                                                                                void *restrict pIn,
                                                                                void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_1vec<uint32_t, uint8_t>(DSPLIB_kernelHandle handle,
                                                                                void *restrict pIn,
                                                                                void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_1vec<uint64_t, uint8_t>(DSPLIB_kernelHandle handle,
                                                                                void *restrict pIn,
                                                                                void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_1vec<int8_t, int8_t>(DSPLIB_kernelHandle handle,
                                                                             void *restrict pIn,
                                                                             void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_1vec<int16_t, int8_t>(DSPLIB_kernelHandle handle,
                                                                              void *restrict pIn,
                                                                              void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_1vec<int32_t, int8_t>(DSPLIB_kernelHandle handle,
                                                                              void *restrict pIn,
                                                                              void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_1vec<int64_t, int8_t>(DSPLIB_kernelHandle handle,
                                                                              void *restrict pIn,
                                                                              void *restrict pOut);

template <typename dataTypeIn, typename dataTypeOut>
DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_2vec(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut)
{
   DSPLIB_integerToBitField_PrivArgs *pKerPrivArgs = (DSPLIB_integerToBitField_PrivArgs *) handle;

   DSPLIB_DEBUGPRINTFN(0, "%s\n", "Enter DSPLIB_integerToBitField_exec_ci_2vec");

   typedef typename c7x::make_full_vector<dataTypeIn>::type  vecIn;
   typedef typename c7x::make_full_vector<dataTypeOut>::type vecOut;
   typedef typename c7x::make_full_vector<uint8_t>::type     vecU8; /* permute/mask arithmetic is unsigned */

   uint8_t *pBlock = pKerPrivArgs->bufPblock;

   __SE_TEMPLATE_v1 se0Params = *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_SE0_PARAM_OFFSET);
   __SA_TEMPLATE_v1 sa0Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_SA0_PARAM_OFFSET);

   /* loop-invariant byte control vectors, one pair per output vector of a group */
   vecU8  ctrl0 = *(vecU8 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_CTRL0_OFFSET);
   vecU8  mask0 = *(vecU8 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_MASK0_OFFSET);
   vecU8  ctrl1 = *(vecU8 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_CTRL1_OFFSET);
   vecU8  mask1 = *(vecU8 *) ((uint8_t *) pBlock + DSPLIB_INTEGERTOBITFIELD_MASK1_OFFSET);
   vecU8  ones  = (vecU8) 1;

   dataTypeIn *restrict pInLocal   = (dataTypeIn *) pIn;
   dataTypeOut *restrict pOutLocal = (dataTypeOut *) pOut;

   int32_t numIter = (int32_t) pKerPrivArgs->numIter;

   __SE0_OPEN(pInLocal, se0Params);
   __SA0_OPEN(sa0Params);

   /* group output spans two vectors: 2 cycles per group */
#pragma MUST_ITERATE(1, , 1)
   for (int32_t iter = 0; iter < numIter; iter++) {
      vecIn  vIn   = c7x::strm_eng<0, vecIn>::get_adv();
      vecU8  vByte = c7x::reinterpret<vecU8>(vIn);

      vecU8  vSel0 = __permute(ctrl0, vByte);
      vecU8  vSel1 = __permute(ctrl1, vByte);
      vecU8  vBit0 = __min(vSel0 & mask0, ones);
      vecU8  vBit1 = __min(vSel1 & mask1, ones);

      __vpred pred0 = c7x::strm_agen<0, vecOut>::get_vpred();
      vecOut *addr0 = c7x::strm_agen<0, vecOut>::get_adv(pOutLocal);
      __vstore_pred(pred0, addr0, c7x::reinterpret<vecOut>(vBit0));

      __vpred pred1 = c7x::strm_agen<0, vecOut>::get_vpred();
      vecOut *addr1 = c7x::strm_agen<0, vecOut>::get_adv(pOutLocal);
      __vstore_pred(pred1, addr1, c7x::reinterpret<vecOut>(vBit1));
   }

   __SE0_CLOSE();
   __SA0_CLOSE();

   return DSPLIB_SUCCESS;
}

template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_2vec<uint8_t, uint8_t>(DSPLIB_kernelHandle handle,
                                                                               void *restrict pIn,
                                                                               void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_2vec<uint16_t, uint8_t>(DSPLIB_kernelHandle handle,
                                                                                void *restrict pIn,
                                                                                void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_2vec<uint32_t, uint8_t>(DSPLIB_kernelHandle handle,
                                                                                void *restrict pIn,
                                                                                void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_2vec<uint64_t, uint8_t>(DSPLIB_kernelHandle handle,
                                                                                void *restrict pIn,
                                                                                void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_2vec<int8_t, int8_t>(DSPLIB_kernelHandle handle,
                                                                             void *restrict pIn,
                                                                             void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_2vec<int16_t, int8_t>(DSPLIB_kernelHandle handle,
                                                                              void *restrict pIn,
                                                                              void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_2vec<int32_t, int8_t>(DSPLIB_kernelHandle handle,
                                                                              void *restrict pIn,
                                                                              void *restrict pOut);
template DSPLIB_STATUS DSPLIB_integerToBitField_exec_ci_2vec<int64_t, int8_t>(DSPLIB_kernelHandle handle,
                                                                              void *restrict pIn,
                                                                              void *restrict pOut);
