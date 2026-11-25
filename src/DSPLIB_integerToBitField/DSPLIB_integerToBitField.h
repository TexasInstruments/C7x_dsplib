// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#ifndef DSPLIB_integerToBitField_IXX_OXX_H_
#define DSPLIB_integerToBitField_IXX_OXX_H_

#include "../common/DSPLIB_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup DSPLIB_integerToBitField DSPLIB_integerToBitField
 * @brief Kernel for converting integers to bit fields.
 *
 * Reference: https://in.mathworks.com/help/comm/ref/int2bit.html
 *
 * This kernel takes a multichannel matrix of integers of size M  x N and expands every
 * integer into its @c numBits least significant bits. The bits of the integers of one channel are written
 * consecutively into one output row, so the output matrix has size (M * numBits) x N. Every output element is
 * 0 or 1.
 *
 * @image html DSPLIB_integerToBitField.svg "integerToBitField block diagram" width=1000px
 *
 * <b>Bit order (bitOrder): </b>
 *
 *  | bitOrder |        Bit order of every integer      |
 *  |----------|----------------------------------------|
 *  |    0     | most significant bit first             |
 *  |    1     | least significant bit first            |
 *
 * Signed integers are converted using their two's complement representation. The application is expected to
 * provide input values that are representable using @c numBits bits, i.e. in [0, 2^numBits - 1] for unsigned
 * and in [-2^(numBits-1), 2^(numBits-1) - 1] for signed input types. Higher bits are ignored.
 *
 * @par Example:
 *
 * Input (1x3) of type int8_t, numBits = 4, bitOrder = 0 (MSB first):
 * \f[
 * \text{In} = \begin{bmatrix} 5 & -1 & -8 \end{bmatrix}
 * \f]
 *
 * Output (1x12) of type int8_t:
 * \f[
 * \text{Out} = \begin{bmatrix} 0&1&0&1 & 1&1&1&1 & 1&0&0&0 \end{bmatrix}
 * \f]
 *
 * With bitOrder = 1 (LSB first) the output is
 * \f[
 * \text{Out} = \begin{bmatrix} 1&0&1&0 & 1&1&1&1 & 0&0&0&1 \end{bmatrix}
 * \f]
 *
 * @note Supported input / output data types:
 *
 *  |  Input data type  | Output data type |
 *  |-------------------|------------------|
 *  | uint8_t, uint16_t, uint32_t, uint64_t | uint8_t |
 *  | int8_t, int16_t, int32_t, int64_t     | int8_t  |
 *
 * @note numBits and bitOrder are runtime parameters set with @ref DSPLIB_integerToBitField_set (see
 *       @ref DSPLIB_integerToBitField_SetArgs). They can be changed any number of times between calls of
 *       @ref DSPLIB_integerToBitField_exec. numBits must be in the range 1 to the bit width of the input data type.
 * @note The kernel writes (input dim_x) * numBits elements per output row. The output buffer given to
 *       @ref DSPLIB_integerToBitField_init must have the same dim_y as the input and a dim_x large enough for the
 *       largest numBits that will be set, i.e. at least (input dim_x) * numBits.
 *
 * @ingroup  DSPLIB
 */
/**@{*/

/**
 * @brief Bit order of the generated bits of every integer
 */
typedef enum {
   DSPLIB_INTEGERTOBITFIELD_MSB_FIRST = 0, /**< Most significant bit first */
   DSPLIB_INTEGERTOBITFIELD_LSB_FIRST = 1  /**< Least significant bit first */
} DSPLIB_integerToBitField_bitOrder;

/**
 * @brief Structure containing the parameters to initialize the kernel
 */
typedef struct {
   /** @brief Variant of the function, refer to @ref DSPLIB_FUNCTION_STYLE     */
   int8_t funcStyle;
} DSPLIB_integerToBitField_InitArgs;

/**
 * @brief Structure containing the runtime parameters of the kernel, passed to @ref DSPLIB_integerToBitField_set
 */
typedef struct {
   /** @brief Number of bits generated for every integer, 1 to bit width of the input data type. */
   uint32_t numBits;
   /** @brief Bit order, refer to @ref DSPLIB_integerToBitField_bitOrder. */
   uint32_t bitOrder;
} DSPLIB_integerToBitField_SetArgs;

/**
 *  @brief        This is a query function to calculate the size of internal
 *                handle
 *  @param [in]   pKerInitArgs  : Pointer to structure holding init parameters
 *  @return       Size of the buffer in bytes
 *  @remarks      Application is expected to allocate buffer of the requested
 *                size and provide it as input to other functions requiring it.
 */
int32_t DSPLIB_integerToBitField_getHandleSize(DSPLIB_integerToBitField_InitArgs *pKerInitArgs);

/**
 *  @brief       This function should be called before the
 *               @ref DSPLIB_integerToBitField_exec function is called. This
 *               function takes care of any one-time operations, such as validating
 *               the buffer parameters and selecting the execution variant. The results of
 *               these operations are stored in the handle. numBits and bitOrder are not
 *               part of the init parameters, they are provided by
 *               @ref DSPLIB_integerToBitField_set.
 *
 *  @param [in]  handle        :  Active handle to the kernel
 *  @param [in]  bufParamsIn   :  Pointer to the structure containing dimensional
 *                                information of input buffer
 *  @param [out] bufParamsOut  :  Pointer to the structure containing dimensional
 *                                information of output buffer. Its dim_x must be at least the
 *                                input dim_x times the largest numBits that will be set.
 *  @param [in]  pKerInitArgs  :  Pointer to the structure holding init parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref DSPLIB_STATUS.
 *
 *  @remarks     Application is expected to provide a valid handle.
 *               @ref DSPLIB_integerToBitField_set must be called after this function and before
 *               @ref DSPLIB_integerToBitField_exec.
 */
DSPLIB_STATUS DSPLIB_integerToBitField_init(DSPLIB_kernelHandle                      handle,
                                            DSPLIB_bufParams2D_t                    *bufParamsIn,
                                            DSPLIB_bufParams2D_t                    *bufParamsOut,
                                            const DSPLIB_integerToBitField_InitArgs *pKerInitArgs);

/**
 *  @brief       Sets the runtime parameters numBits and bitOrder used by the kernel.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pKerSetArgs : Pointer to the structure holding the set parameters
 *
 *  @details     This function validates the parameters, and reconfigures the kernel (loop geometry and, for the
 *               C7x implementation, the streaming engine/address generator configuration and the bit
 *               control vectors) for the new numBits and bitOrder. It can be called any number of times
 *               between calls of @ref DSPLIB_integerToBitField_exec, which allows numBits and bitOrder to
 *               be changed at runtime.
 *               numBits must be in the range 1 to the bit width of the input data type, bitOrder must be a
 *               value of @ref DSPLIB_integerToBitField_bitOrder, and the output buffer given to
 *               @ref DSPLIB_integerToBitField_init must be large enough, i.e. its dim_x must be at least
 *               (input dim_x) * numBits. If a parameter is invalid, the error is returned and the previously
 *               set parameters are kept.
 *
 *  @return      Status value indicating success or failure. Refer to @ref DSPLIB_STATUS.
 *
 *  @remarks     Must be called after @ref DSPLIB_integerToBitField_init and before
 *               @ref DSPLIB_integerToBitField_exec. Not to be called concurrently with
 *               @ref DSPLIB_integerToBitField_exec on the same handle.
 */
DSPLIB_STATUS DSPLIB_integerToBitField_set(DSPLIB_kernelHandle                     handle,
                                           const DSPLIB_integerToBitField_SetArgs *pKerSetArgs);

/**
 *  @brief       Retrieves the parameters last passed successfully to @ref DSPLIB_integerToBitField_set.
 *
 *  @param [in]  handle       : Active handle to the kernel
 *  @param [out] pKerSetArgs  : Pointer to the structure where the current parameters are stored
 *
 *  @return      Status value indicating success or failure. Refer to @ref DSPLIB_STATUS.
 *               DSPLIB_ERR_FAILURE is returned if @ref DSPLIB_integerToBitField_set has not been called yet.
 */
DSPLIB_STATUS DSPLIB_integerToBitField_get(DSPLIB_kernelHandle handle, DSPLIB_integerToBitField_SetArgs *pKerSetArgs);

/**
 *  @brief       This function checks the validity of the parameters passed to
 *               @ref DSPLIB_integerToBitField_init function. This function
 *               is called with the same parameters as the
 *               @ref DSPLIB_integerToBitField_init, and this function
 *               must be called before the
 *               @ref DSPLIB_integerToBitField_init is called.
 *
 *  @param [in]  handle        :  Active handle to the kernel
 *  @param [in]  bufParamsIn   :  Pointer to the structure containing dimensional
 *                                information of input buffer
 *  @param [out] bufParamsOut  :  Pointer to the structure containing dimensional
 *                                information of output buffer
 *  @param [in]  pKerInitArgs  :  Pointer to the structure holding init parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref DSPLIB_STATUS.
 *
 *  @remarks     None
 */
DSPLIB_STATUS
DSPLIB_integerToBitField_init_checkParams(DSPLIB_kernelHandle                      handle,
                                          const DSPLIB_bufParams2D_t              *bufParamsIn,
                                          const DSPLIB_bufParams2D_t              *bufParamsOut,
                                          const DSPLIB_integerToBitField_InitArgs *pKerInitArgs);

/**
 *  @brief       This function checks the validity of the parameters passed to
 *               @ref DSPLIB_integerToBitField_exec function.
 *
 *  @param [in]  handle    :  Active handle to the kernel
 *  @param [in]  pIn       :  Pointer to the input buffer
 *  @param [out] pOut      :  Pointer to the output buffer
 *
 *  @return      Status value indicating success or failure. Refer to @ref DSPLIB_STATUS.
 *
 *  @remarks     None
 */
DSPLIB_STATUS DSPLIB_integerToBitField_exec_checkParams(DSPLIB_kernelHandle handle,
                                                        const void *restrict pIn,
                                                        const void *restrict pOut);

/**
 *  @brief       This function is the main kernel compute function.
 *
 *  @param [in]  handle     : Active handle to the kernel
 *  @param [in]  pIn        : Pointer to buffer holding the input buffer
 *  @param [out] pOut       : Pointer to buffer holding the output buffer
 *
 *  @return      Status value indicating success or failure. Refer to @ref DSPLIB_STATUS.
 *
 *  @remarks     Before calling this function, application is expected to call
 *               @ref DSPLIB_integerToBitField_init and @ref DSPLIB_integerToBitField_set.
 *               This ensures resource configuration and error checks are done
 *               only once for several invocations of this function.
 */
DSPLIB_STATUS DSPLIB_integerToBitField_exec(DSPLIB_kernelHandle handle, void *restrict pIn, void *restrict pOut);

/**
 *  @brief        This funtion is called to calculate the arch cycles and
 *                estimate cycles of the loop used in the execution kernel.
 *
 *  @param [in]  handle         :  Active handle to the kernel
 *  @param [in]  archCycles     :  Arch cycles used in that particluar kernel
 *  @param [in]  estCycles      :  Cycles estimated for that particular kenel
 *
 *  @remarks     None
 */
void DSPLIB_integerToBitField_perfEst(DSPLIB_kernelHandle handle, uint64_t *archCycles, uint64_t *estCycles);
/** @} */

#ifdef __cplusplus
}
#endif

#endif /* DSPLIB_integerToBitField_IXX_OXX_H_ */
