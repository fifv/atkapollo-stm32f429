#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdlib.h>

uint32_t lwip_port_rand(void) {
    return (uint32_t)rand();
}


uint32_t sys_now(void) {
    return HAL_GetTick();
}
