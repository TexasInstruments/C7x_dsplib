# Copyright (C) 2026 Texas Instruments Incorporated
#
# SPDX-License-Identifier: Apache-2.0

from __future__ import print_function
from subprocess import call
from sys import platform

import os


def out_dType(dTypeIn):
    """Unsigned integer input -> uint8_t bits, signed integer input -> int8_t bits"""
    return "uint8_t" if dTypeIn[0] == "u" else "int8_t"


def write_attributes(f, attributes, stringToWrite):
    f.write("#ifdef WIN32\n")
    f.write(stringToWrite)
    f.write("#else\n")
    f.write(attributes + stringToWrite)
    f.write("#endif\n")
    f.write("{\n")


def write_array(f, name, dType, data):
    """Write a 2D numpy array row by row (one row per channel) as a C array"""
    attributes = '__attribute__((section(".staticData"))) static '
    write_attributes(f, attributes, dType + " " + name + "[]=\n")
    for row in data:
        for val in row:
            print("{:>2}".format(int(val)), file=f, end=", ")
        print(" ", file=f)
    f.write("\n};")
    f.write("\n\n")


def write_header_file(inp, out, testCase, headerFileName):
    testId = testCase["ID"]
    dTypeIn = testCase["dType"]
    dTypeOut = out_dType(dTypeIn)

    outputDir = "../../DSPLIB_integerToBitField/test_data/"
    os.makedirs(outputDir, exist_ok=True)

    with open(outputDir + headerFileName, "w") as f:
        write_array(f, "staticRefInCase" + str(testId), dTypeIn, inp)
        write_array(f, "staticRefOutCase" + str(testId), dTypeOut, out)

    if platform == "linux" or platform == "linux2":
        call(["indent", "-nut", "-i3", "-l100", outputDir + headerFileName])
        call(["rm", "-f", outputDir + headerFileName + "~"])  # remove backup file
