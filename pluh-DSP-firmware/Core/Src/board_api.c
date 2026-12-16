#include <string.h>
#include "stm32g0xx_hal.h"
#include "bsp/board_api.h"

uint32_t tusb_time_millis_api(void)
{ return HAL_GetTick(); }

size_t board_get_unique_id(uint8_t id[], size_t max_len)
{
    size_t len = max_len < 12 ? max_len : 12;
    memcpy(id, (const void *)UID_BASE, len); /* chip ID, used as USB serial */
    return len;
}
