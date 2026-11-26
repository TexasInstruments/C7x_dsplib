// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#ifndef DSPLIB_INTEGERTOBITFIELD_IXX_OXX_PRIV_H_
#define DSPLIB_INTEGERTOBITFIELD_IXX_OXX_PRIV_H_

#include "../common/DSPLIB_utility.h"
#include "DSPLIB_integerToBitField.h"

/*******************************************************************************
 * pBlock layout (one SE_PARAM_SIZE slot each):
 *   SE0 template | SA0 template | ctrl0 | mask0 | ctrl1 | mask1
 * ctrl/mask are byte-lane control vectors (one full uchar vector each) used by
 * DSPLIB_integerToBitField_exec_ci_1vec. Slot 1 (ctrl1/mask1) is only used by
 * DSPLIB_integerToBitField_exec_ci_2vec, when one input integer expands to more output bytes than one
 * vector holds.
 ******************************************************************************/
#define DSPLIB_INTEGERTOBITFIELD_SE0_PARAM_OFFSET (0)
#define DSPLIB_INTEGERTOBITFIELD_SA0_PARAM_OFFSET (DSPLIB_INTEGERTOBITFIELD_SE0_PARAM_OFFSET + SE_PARAM_SIZE)
#define DSPLIB_INTEGERTOBITFIELD_CTRL0_OFFSET (DSPLIB_INTEGERTOBITFIELD_SA0_PARAM_OFFSET + SE_PARAM_SIZE)
#define DSPLIB_INTEGERTOBITFIELD_MASK0_OFFSET (DSPLIB_INTEGERTOBITFIELD_CTRL0_OFFSET + SE_PARAM_SIZE)
#define DSPLIB_INTEGERTOBITFIELD_CTRL1_OFFSET (DSPLIB_INTEGERTOBITFIELD_MASK0_OFFSET + SE_PARAM_SIZE)
#define DSPLIB_INTEGERTOBITFIELD_MASK1_OFFSET (DSPLIB_INTEGERTOBITFIELD_CTRL1_OFFSET + SE_PARAM_SIZE)

/*! @brief Size of the bufPblock array of @ref DSPLIB_integerToBitField_PrivArgs */
#define DSPLIB_INTEGERTOBITFIELD_PBLOCK_SIZE (6 * SE_PARAM_SIZE)

/*!
 *  @brief This is a function pointer type that conforms to the
 *         declaration of @ref DSPLIB_integerToBitField_exec_cn and
 *         @ref DSPLIB_integerToBitField_exec_ci_1vec.
 */
typedef DSPLIB_STATUS (*pFxnDSPLIB_integerToBitField_exec)(DSPLIB_kernelHandle handle,
                                                           void *restrict pIn,
                                                           void *restrict pOut);

/*!
 *  @brief Computes the blocking used by the C7x implementation.
 *
 *  @details The input row is split into groups of @c groupSize consecutive integers. One group is delivered
 *           by one streaming-engine vector and expands to @c groupSize * numBits consecutive output bytes,
 *           which are written as one output vector (@ref DSPLIB_integerToBitField_exec_ci_1vec). If one integer
 *           alone expands to more bytes than one output vector holds (numBits > laneOut, only possible for
 *           64-bit input on 256-bit devices), the group is a single integer and its output is written as two
 *           output vectors (@ref DSPLIB_integerToBitField_exec_ci_2vec). The vector width is derived from the
 *           device-native uchar vector (vector-length agnostic).
 *
 *  @param [in]  dimX        : Integers per input row
 *  @param [in]  numBits     : Bits generated per integer
 *  @param [in]  eleBytes    : Size of the input data type in bytes
 *  @param [out] groupSize   : Integers per group
 *  @param [out] numGroups   : Groups per row
 */
void DSPLIB_integerToBitField_geometry(uint32_t  dimX,
                                       uint32_t  numBits,
                                       uint32_t  eleBytes,
                                       uint32_t *groupSize,
                                       uint32_t *numGroups);

/*!
 *  @brief Initialization function for the C7x implementation. Called from
 *         @ref DSPLIB_integerToBitField_set. The streaming-engine configuration
 *         and the control vectors depend on numBits and bitOrder.
 *         The execution variant (@ref DSPLIB_integerToBitField_exec_ci_1vec if one integer's output
 *         (numBits bytes) fits one output vector, otherwise @ref DSPLIB_integerToBitField_exec_ci_2vec)
 *         is selected by @ref DSPLIB_integerToBitField_set.
 *
 *  @tparam dataTypeIn   : Element type of the input buffer
 *  @tparam dataTypeOut  : Element type of the output buffer (int8_t for signed input, uint8_t for unsigned input)
 *
 *  @param [in]  handle       : Active handle to the kernel
 *  @param [in]  numBits      : Validated number of bits per integer
 *  @param [in]  bitOrder     : Validated bit order
 *
 *  @return      Status value indicating success or failure. Refer to @ref DSPLIB_STATUS.
 */
template <typename dataTypeIn, typename dataTypeOut>
extern DSPLIB_STATUS DSPLIB_integerToBitField_init_ci(DSPLIB_kernelHandle handle, uint32_t numBits, uint32_t bitOrder);

/*!
 *  @brief Main execution function for the C7x implementation of the kernel.
 *
 *  @details SE0 delivers one group of input integers per vector, a byte permute gathers for every output
 *           lane the input byte holding its bit, a per-lane bit mask isolates the bit and SA0 stores the
 *           0/1 bytes with a predicate covering exactly the group's output bytes.
 *
 *  @tparam dataTypeIn   : Element type of the input buffer
 *  @tparam dataTypeOut  : Element type of the output buffer (int8_t for signed input, uint8_t for unsigned input)
 *
 *  @param [in]  handle       : Active handle to the kernel
 *  @param [in]  pIn          : Pointer to buffer holding the input buffer
 *  @param [out] pOut         : Pointer to buffer holding the output buffer
 *
 *  @return      Status value indicating success or failure. Refer to @ref DSPLIB_STATUS.
 */
template <typename dataTypeIn, typename dataTypeOut>
extern DSPLIB_STATUS
DSPLIB_integerToBitField_exec_ci_1vec(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut);

/*!
 *  @brief Execution function for the C7x implementation when one input integer expands to more output
 *         bytes than one vector holds (numBits > output vector byte width).
 *
 *  @details Same scheme as @ref DSPLIB_integerToBitField_exec_ci_1vec with one integer per SE vector, but the
 *           output of every integer is generated by two byte permutes (control vectors ctrl0/ctrl1) and written
 *           as two output vectors, SA0 advancing twice per integer.
 *
 *  @tparam dataTypeIn   : Element type of the input buffer
 *  @tparam dataTypeOut  : Element type of the output buffer (int8_t for signed input, uint8_t for unsigned input)
 *
 *  @param [in]  handle       : Active handle to the kernel
 *  @param [in]  pIn          : Pointer to buffer holding the input buffer
 *  @param [out] pOut         : Pointer to buffer holding the output buffer
 *
 *  @return      Status value indicating success or failure. Refer to @ref DSPLIB_STATUS.
 */
template <typename dataTypeIn, typename dataTypeOut>
extern DSPLIB_STATUS
DSPLIB_integerToBitField_exec_ci_2vec(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut);

/*!
 *  @brief This function is the main execution function for the natural
 *         C implementation of the kernel. The function declaration conforms to
 *         the declaration of @ref DSPLIB_integerToBitField_exec.
 *
 *  @details For every input integer, numBits bits are written to the output row, MSB first or LSB first
 *           according to the bitOrder given to @ref DSPLIB_integerToBitField_set.
 *
 *  @tparam dataTypeIn   : Element type of the input buffer
 *  @tparam dataTypeOut  : Element type of the output buffer
 *
 *  @param [in]  handle       : Active handle to the kernel
 *  @param [in]  pIn          : Pointer to buffer holding the input buffer
 *  @param [out] pOut         : Pointer to buffer holding the output buffer
 *
 *  @return      Status value indicating success or failure. Refer to @ref DSPLIB_STATUS.
 */
template <typename dataTypeIn, typename dataTypeOut>
extern DSPLIB_STATUS
DSPLIB_integerToBitField_exec_cn(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut);

/*!
 * @brief Structure that is reserved for internal use by the kernel
 */
typedef struct {
   /*! @brief Function pointer to point to the right execution variant */
   pFxnDSPLIB_integerToBitField_exec execute;

   uint32_t dim_x;      /**< \brief Width of input buffer (integers per row). */
   uint32_t dim_y;      /**< \brief Height of buffer (number of rows). */
   uint32_t dimOut_x;   /**< \brief Width of output buffer in elements. */
   int32_t  strideIn;   /**< \brief Stride in Y dimension in elements of input. */
   int32_t  strideOut;  /**< \brief Stride in Y dimension in elements of output. */
   uint32_t dataTypeIn; /**< \brief Data type of input, copied from the buffer parameters. */
   uint32_t isSet;      /**< \brief 1 once DSPLIB_integerToBitField_set has succeeded, else 0. */
   uint32_t numIter;    /**< \brief Loop trip count of the C7x kernel (dim_y * groups per row). */
   /*! @brief Init arguments, copied in DSPLIB_integerToBitField_init */
   DSPLIB_integerToBitField_InitArgs initArgs;
   /*! @brief Set arguments from the last successful DSPLIB_integerToBitField_set call */
   DSPLIB_integerToBitField_SetArgs setArgs;
   /*! @brief Buffer to save SE & SA configuration parameters and the byte control vectors */
   uint8_t bufPblock[DSPLIB_INTEGERTOBITFIELD_PBLOCK_SIZE];
} DSPLIB_integerToBitField_PrivArgs;

#endif /* DSPLIB_INTEGERTOBITFIELD_IXX_OXX_PRIV_H_ */
