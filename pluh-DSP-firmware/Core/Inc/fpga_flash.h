/* iCE40 FPGA and its W25Q32JV configuration flash.
 *
 * The STM32 and the FPGA share the flash's SPI bus, and only one side may drive it:
 *   fpga_flash_acquire()  FPGA held in reset, the STM32 owns the bus
 *   fpga_flash_release()  the STM32 lets go, FPGA stays in reset
 *   fpga_boot()           the STM32 lets go, FPGA leaves reset and loads its bitstream
 */
#ifndef FPGA_FLASH_H
#define FPGA_FLASH_H

#include <stdbool.h>
#include <stdint.h>
#include "main.h"

#define FPGA_FLASH_SECTOR_SIZE 4096u
#define FPGA_FLASH_PAGE_SIZE   256u
#define FPGA_BOOT_TIMEOUT_MS   500u

typedef struct {
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;
    GPIO_TypeDef *creset_port;
    uint16_t creset_pin;
    GPIO_TypeDef *cdone_port;
    uint16_t cdone_pin;
} fpga_t;

/* Holds the FPGA in reset and drives /CS high. Call once, with the struct filled in. */
void fpga_init(fpga_t *fpga);

/* Releases the bus, takes the FPGA out of reset and waits up to FPGA_BOOT_TIMEOUT_MS for CDONE.
 * Returns true if the FPGA configured itself from the flash. */
bool fpga_boot(fpga_t *fpga);

/* Puts the FPGA in reset, takes the bus, wakes the flash and checks its JEDEC ID. */
bool fpga_flash_acquire(fpga_t *fpga);

/* Releases the bus. The FPGA stays in reset. */
bool fpga_flash_release(fpga_t *fpga);

/* These need the bus acquired. Erase addresses must be sector-aligned, and program only writes
 * to erased flash. */
bool fpga_flash_erase_sector(fpga_t *fpga, uint32_t addr);
bool fpga_flash_program(fpga_t *fpga, uint32_t addr, const uint8_t *data, uint32_t len);
bool fpga_flash_read(fpga_t *fpga, uint32_t addr, uint8_t *dst, uint32_t len);
bool fpga_flash_verify(fpga_t *fpga, uint32_t addr, const uint8_t *data, uint32_t len);

#endif
