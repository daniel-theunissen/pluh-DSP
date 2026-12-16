/* USB DFU to the FPGA's configuration flash.
 *
 *   dfu-util -d cafe:4003 -a 0 -D top.bin
 *
 * The USB callbacks only record what the host sent. dfu_fpga_task() does the slow work in the
 * main loop and reports back with tud_dfu_finish_flashing(), so nothing needs locking.
 * The image goes to flash address 0, where the iCE40 looks for its bitstream.
 */
#include "dfu_fpga.h"

#include <stdbool.h>
#include <stdint.h>
#include "tusb.h"
#include "fpga_flash.h"

static fpga_t fpga;

static struct {
    bool have_block; /* waiting for dfu_fpga_task() */
    bool manifest;   /* host sent the final zero-length block */
    bool session;    /* the STM32 owns the bus */
    uint16_t block;
    uint16_t len;
    uint8_t const *data; /* valid until tud_dfu_finish_flashing() */
    uint32_t addr;       /* next flash address to write */
} s;

void dfu_fpga_init(SPI_HandleTypeDef *hspi)
{
    fpga = (fpga_t){
        .hspi        = hspi,
        .cs_port     = SPI1_CSN_GPIO_Port,
        .cs_pin      = SPI1_CSN_Pin,
        .creset_port = CRESETN_GPIO_Port,
        .creset_pin  = CRESETN_Pin,
        .cdone_port  = CDONE_GPIO_Port,
        .cdone_pin   = CDONE_Pin,
    };
    fpga_init(&fpga);
    fpga_boot(&fpga);
}

/* How long (ms) the host should wait before asking whether we're done. */
uint32_t tud_dfu_get_timeout_cb(uint8_t alt, uint8_t state)
{
    (void)alt;
    if (state == DFU_DNBUSY) return 100; /* one sector erase + 16 page programs */
    if (state == DFU_MANIFEST) return FPGA_BOOT_TIMEOUT_MS + 100;
    return 0;
}

void tud_dfu_download_cb(uint8_t alt, uint16_t block_num, uint8_t const *data, uint16_t length)
{
    if (alt != 0) {
        tud_dfu_finish_flashing(DFU_STATUS_ERR_TARGET);
        return;
    }
    s.block      = block_num;
    s.data       = data;
    s.len        = length;
    s.have_block = true;
}

void tud_dfu_manifest_cb(uint8_t alt)
{
    (void)alt;
    s.manifest = true;
}

void tud_dfu_abort_cb(uint8_t alt)
{
    (void)alt;
    s.have_block = false;
    s.manifest   = false;
    if (s.session) {
        fpga_flash_release(&fpga);
        s.session = false;
    }
}

void dfu_fpga_task(void)
{
    if (s.have_block) {
        s.have_block   = false;
        uint8_t status = DFU_STATUS_OK;

        if (s.block == 0) { /* start of a new download */
            if (s.session) fpga_flash_release(&fpga);
            s.addr    = 0;
            s.session = fpga_flash_acquire(&fpga);
        }

        if (!s.session) {
            status = DFU_STATUS_ERR_TARGET;
        } else {
            uint32_t a = s.addr, end = a + s.len;
            /* Erase every sector that starts inside this block. */
            uint32_t first = (a + FPGA_FLASH_SECTOR_SIZE - 1u) & ~(FPGA_FLASH_SECTOR_SIZE - 1u);
            for (uint32_t sec = first; sec < end && status == DFU_STATUS_OK;
                 sec += FPGA_FLASH_SECTOR_SIZE) {
                if (!fpga_flash_erase_sector(&fpga, sec)) status = DFU_STATUS_ERR_ERASE;
            }
            if (status == DFU_STATUS_OK && !fpga_flash_program(&fpga, a, s.data, s.len))
                status = DFU_STATUS_ERR_PROG;
            if (status == DFU_STATUS_OK && !fpga_flash_verify(&fpga, a, s.data, s.len))
                status = DFU_STATUS_ERR_VERIFY;
            s.addr += s.len;
        }

        if (status != DFU_STATUS_OK && s.session) {
            fpga_flash_release(&fpga);
            s.session = false;
        }
        tud_dfu_finish_flashing(status);
    }

    if (s.manifest) {
        s.manifest     = false;
        uint8_t status = DFU_STATUS_OK;
        if (!s.session) {
            status = DFU_STATUS_ERR_NOTDONE;
        } else {
            s.session = false;
            if (!fpga_boot(&fpga)) status = DFU_STATUS_ERR_FIRMWARE;
        }
        tud_dfu_finish_flashing(status);
    }
}
