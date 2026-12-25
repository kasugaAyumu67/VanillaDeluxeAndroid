#pragma once

// How the libraries for the devices on the other processor's serial bus (touch panel, microphone, power management) ask it
// for something: a command and its parameters, 16 bits in each word.
#include "Nitro/Pxi.hpp"

#define SPI_PXI_START 0x02000000
#define SPI_PXI_END 0x01000000
#define SPI_PXI_COMMAND(command) ((command) << 8)
#define SPI_PXI_WORD(index, data) ((index) << 16 | ((data) & 0xFFFF))       // the first has the command and 8 bits
#define SPI_PXI_LOW(value) ((u32)(value) & 0xFFFF)
#define SPI_PXI_HIGH(value) ((u32)(value) >> 16)

// The answer has the command too.
#define SPI_PXI_ANSWER_COMMAND(data) (u16)(((data) & 0x7F00) >> 8)
#define SPI_PXI_ANSWER_RESULT(data) (u16)((data) & 0xFF)

enum SPIPXIResult {
    SPI_PXI_RESULT_SUCCESS,
    SPI_PXI_RESULT_INVALID_COMMAND,
    SPI_PXI_RESULT_INVALID_PARAMETER,
    SPI_PXI_RESULT_ILLEGAL_STATUS,
    SPI_PXI_RESULT_EXCLUSIVE            // another one uses the bus
};
