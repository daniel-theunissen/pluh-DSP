/* iCE40 FPGA and its W25Q32JV configuration flash. See fpga_flash.h. */
#include "fpga_flash.h"

#include <string.h>

/* W25Q32JV commands. */
#define CMD_WREN       0x06
#define CMD_RDSR1      0x05
#define CMD_READ       0x03
#define CMD_PP         0x02
#define CMD_SE4K       0x20
#define CMD_RDID       0x9F
#define CMD_RELEASE_PD 0xAB

#define SR1_BUSY 0x01
#define SR1_WEL  0x02

#define JEDEC_MFR_WINBOND 0xEF

#define SPI_TIMEOUT_MS     100u  /* per HAL call */
#define ERASE_TIMEOUT_MS   1000u /* datasheet max 400 ms */
#define PROGRAM_TIMEOUT_MS 100u  /* datasheet max 3 ms */
#define WAKE_DELAY_MS      1u    /* datasheet max 3 us */
#define READ_CHUNK         4096u /* HAL transfer sizes are 16-bit */

static void cs_low(fpga_t *fpga)
{ HAL_GPIO_WritePin(fpga->cs_port, fpga->cs_pin, GPIO_PIN_RESET); }

static void cs_high(fpga_t *fpga)
{ HAL_GPIO_WritePin(fpga->cs_port, fpga->cs_pin, GPIO_PIN_SET); }

static bool spi_tx(fpga_t *fpga, const uint8_t *data, uint16_t len)
{ return HAL_SPI_Transmit(fpga->hspi, data, len, SPI_TIMEOUT_MS) == HAL_OK; }

static bool spi_rx(fpga_t *fpga, uint8_t *dst, uint32_t len)
{
    while (len) {
        uint16_t n = (len > READ_CHUNK) ? READ_CHUNK : (uint16_t)len;
        if (HAL_SPI_Receive(fpga->hspi, dst, n, SPI_TIMEOUT_MS) != HAL_OK) return false;
        dst += n;
        len -= n;
    }
    return true;
}

static bool send_cmd(fpga_t *fpga, uint8_t cmd)
{
    cs_low(fpga);
    bool ok = spi_tx(fpga, &cmd, 1);
    cs_high(fpga);
    return ok;
}

static bool read_reg(fpga_t *fpga, uint8_t cmd, uint8_t *dst, uint32_t len)
{
    cs_low(fpga);
    bool ok = spi_tx(fpga, &cmd, 1) && spi_rx(fpga, dst, len);
    cs_high(fpga);
    return ok;
}

/* Leaves /CS low for the data phase. The caller raises it. */
static bool start_addr_cmd(fpga_t *fpga, uint8_t cmd, uint32_t addr)
{
    uint8_t buf[4] = {cmd, (uint8_t)(addr >> 16), (uint8_t)(addr >> 8), (uint8_t)addr};
    cs_low(fpga);
    return spi_tx(fpga, buf, sizeof buf);
}

static bool wait_ready(fpga_t *fpga, uint32_t timeout_ms)
{
    uint32_t t0 = HAL_GetTick();
    uint8_t sr1;

    for (;;) {
        if (!read_reg(fpga, CMD_RDSR1, &sr1, 1)) return false;
        if (!(sr1 & SR1_BUSY)) return true;
        if (HAL_GetTick() - t0 > timeout_ms) return false;
    }
}

static bool write_enable(fpga_t *fpga)
{
    uint8_t sr1;
    return send_cmd(fpga, CMD_WREN) && read_reg(fpga, CMD_RDSR1, &sr1, 1) && (sr1 & SR1_WEL);
}

static void hold_reset(fpga_t *fpga)
{ HAL_GPIO_WritePin(fpga->creset_port, fpga->creset_pin, GPIO_PIN_RESET); }

static void cs_pin_init(fpga_t *fpga)
{
    GPIO_InitTypeDef g = {0};

    cs_high(fpga); /* set the level before the pin starts driving */
    g.Pin   = fpga->cs_pin;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(fpga->cs_port, &g);
}

void fpga_init(fpga_t *fpga)
{
    hold_reset(fpga);
    cs_high(fpga);
}

bool fpga_boot(fpga_t *fpga)
{
    /* If the bus can't be released, stay in reset rather than have both sides drive it. */
    if (!fpga_flash_release(fpga)) return false;

    HAL_GPIO_WritePin(fpga->creset_port, fpga->creset_pin, GPIO_PIN_SET);

    uint32_t t0 = HAL_GetTick();
    while (HAL_GetTick() - t0 < FPGA_BOOT_TIMEOUT_MS) {
        if (HAL_GPIO_ReadPin(fpga->cdone_port, fpga->cdone_pin) == GPIO_PIN_SET) return true;
    }
    return false;
}

bool fpga_flash_acquire(fpga_t *fpga)
{
    uint8_t id[3];

    hold_reset(fpga); /* FPGA off the bus first */

    if (HAL_SPI_Init(fpga->hspi) != HAL_OK) return false;
    cs_pin_init(fpga);

    if (!send_cmd(fpga, CMD_RELEASE_PD)) return false; /* harmless if not powered down */
    HAL_Delay(WAKE_DELAY_MS);

    if (!read_reg(fpga, CMD_RDID, id, sizeof id)) return false;
    return id[0] == JEDEC_MFR_WINBOND;
}

bool fpga_flash_release(fpga_t *fpga)
{
    bool ok = HAL_SPI_DeInit(fpga->hspi) == HAL_OK;
    HAL_GPIO_DeInit(fpga->cs_port, fpga->cs_pin); /* the FPGA drives /CS while booting */
    return ok;
}

bool fpga_flash_erase_sector(fpga_t *fpga, uint32_t addr)
{
    if (addr & (FPGA_FLASH_SECTOR_SIZE - 1u)) return false;
    if (!write_enable(fpga)) return false;

    bool ok = start_addr_cmd(fpga, CMD_SE4K, addr);
    cs_high(fpga);

    bool ready = wait_ready(fpga, ERASE_TIMEOUT_MS); /* wait even if the command failed */
    return ok && ready;
}

bool fpga_flash_program(fpga_t *fpga, uint32_t addr, const uint8_t *data, uint32_t len)
{
    while (len) {
        /* A page program must not cross a page boundary. */
        uint32_t chunk = FPGA_FLASH_PAGE_SIZE - (addr & (FPGA_FLASH_PAGE_SIZE - 1u));
        if (chunk > len) chunk = len;

        if (!write_enable(fpga)) return false;

        bool ok = start_addr_cmd(fpga, CMD_PP, addr) && spi_tx(fpga, data, (uint16_t)chunk);
        cs_high(fpga);

        bool ready = wait_ready(fpga, PROGRAM_TIMEOUT_MS); /* wait even if the command failed */
        if (!ok || !ready) return false;

        addr += chunk;
        data += chunk;
        len -= chunk;
    }
    return true;
}

bool fpga_flash_read(fpga_t *fpga, uint32_t addr, uint8_t *dst, uint32_t len)
{
    bool ok = start_addr_cmd(fpga, CMD_READ, addr) && spi_rx(fpga, dst, len);
    cs_high(fpga);
    return ok;
}

bool fpga_flash_verify(fpga_t *fpga, uint32_t addr, const uint8_t *data, uint32_t len)
{
    uint8_t buf[64];

    while (len) {
        uint32_t n = (len > sizeof buf) ? sizeof buf : len;
        if (!fpga_flash_read(fpga, addr, buf, n)) return false;
        if (memcmp(buf, data, n) != 0) return false;
        addr += n;
        data += n;
        len -= n;
    }
    return true;
}
