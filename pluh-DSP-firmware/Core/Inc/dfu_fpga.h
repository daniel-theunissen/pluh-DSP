#ifndef DFU_FPGA_H
#define DFU_FPGA_H
#include "main.h"

/* Sets up the FPGA and its flash on hspi, then boots the FPGA. */
void dfu_fpga_init(SPI_HandleTypeDef *hspi);

/* Call from the main loop, right after tud_task(). */
void dfu_fpga_task(void);

#endif
