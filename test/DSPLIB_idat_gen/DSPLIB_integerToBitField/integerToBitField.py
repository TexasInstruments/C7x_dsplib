import numpy as np


class IntegerToBitField:
    """Integer to bit field operation for test data generation."""

    MSB_FIRST = 0
    LSB_FIRST = 1

    _TYPES = {
        "int8_t": (np.int8, 8),
        "int16_t": (np.int16, 16),
        "int32_t": (np.int32, 32),
        "int64_t": (np.int64, 64),
        "uint8_t": (np.uint8, 8),
        "uint16_t": (np.uint16, 16),
        "uint32_t": (np.uint32, 32),
        "uint64_t": (np.uint64, 64),
    }

    def __init__(self, dType="uint8_t", width=1, height=1, numBits=8,
                 bitOrder=0, strideInElements=1, strideOutElements=1,
                 testType="STATIC", numReps=1):
        """Initialize integerToBitField operation.

        Args:
            dType: Input data type (int8_t/16/32/64 or uint8_t/16/32/64)
            width: Number of integers per row (numSamples)
            height: Number of rows (numChannels)
            numBits: Number of bits generated per integer (1..type width)
            bitOrder: 0 = MSB first (as int2bit), 1 = LSB first
            strideInElements: Input row stride in elements
            strideOutElements: Output row stride in elements
            testType: Test pattern ("STATIC" or "RANDOM")
            numReps: Number of test repetitions

        """
        if dType not in self._TYPES:
            raise ValueError("Unsupported dType %s (integer types only)" % dType)
        self._dType = dType
        self._numpy_dtype, self._typeBits = self._TYPES[dType]
        if numBits < 1 or numBits > self._typeBits:
            raise ValueError("numBits=%d is invalid for %s (must be 1..%d)"
                             % (numBits, dType, self._typeBits))
        if bitOrder not in (self.MSB_FIRST, self.LSB_FIRST):
            raise ValueError("bitOrder must be 0 (MSB first) or 1 (LSB first)")
        self._width = width
        self._height = height
        self._numBits = numBits
        self._bitOrder = bitOrder
        self._strideInElements = strideInElements
        self._strideOutElements = strideOutElements
        self._testType = testType
        self._numReps = numReps

        self._isSigned = dType[0] != "u"
        self._numpy_out_dtype = np.int8 if self._isSigned else np.uint8
        self._outDType = "int8_t" if self._isSigned else "uint8_t"
        self._set_minmax_values()
        self._totalElements = width * height

    def _set_minmax_values(self):
        """Set the min/max values representable in numBits bits."""
        if self._isSigned:
            self._minVal = -(1 << (self._numBits - 1))
            self._maxVal = (1 << (self._numBits - 1)) - 1
        else:
            self._minVal = 0
            self._maxVal = (1 << self._numBits) - 1

    def check_fits(self, inData):
        """Raise ValueError if any input value cannot be represented in numBits bits."""
        dMin, dMax = int(inData.min()), int(inData.max())
        if dMin < self._minVal or dMax > self._maxVal:
            raise ValueError(
                "Input values [%d, %d] do not fit in %d bits for %s (allowed [%d, %d])"
                % (dMin, dMax, self._numBits, self._dType, self._minVal, self._maxVal))

    def generate_input_data(self):
        """Generate random input matrix within the numBits range.

        Returns:
            ndarray: Input data with shape (height, width)

        """
        inData = np.random.default_rng().integers(
            low=self._minVal, high=self._maxVal, size=(self._height, self._width),
            dtype=self._numpy_dtype, endpoint=True)
        # exercise the range limits
        inData[0, 0] = self._minVal
        if self._width > 1:
            inData[0, 1] = self._maxVal
        return inData

    def exec(self, inData):
        """Expand every integer into its numBits bits.

        Args:
            inData: Input data array with shape (height, width)

        Returns:
            ndarray: Bits with shape (height, width * numBits), uint8 (unsigned
                     input) or int8 (signed input)

        """
        self.check_fits(inData)
        height, width = inData.shape
        # two's complement bit pattern as unsigned 64-bit
        u = inData.astype(self._numpy_dtype).astype(np.uint64)
        if self._bitOrder == self.MSB_FIRST:
            shifts = np.arange(self._numBits - 1, -1, -1, dtype=np.uint64)
        else:
            shifts = np.arange(0, self._numBits, dtype=np.uint64)
        bits = (u[:, :, None] >> shifts[None, None, :]) & np.uint64(1)
        return bits.reshape(height, width * self._numBits).astype(self._numpy_out_dtype)

    def get_data_type_info(self):
        """Get data type information (min/max values and numpy type).

        Returns:
            dict: Data type metadata

        """
        return {
            'dType': self._dType,
            'outDType': self._outDType,
            'minVal': self._minVal,
            'maxVal': self._maxVal,
            'numpy_dtype': self._dType
        }
