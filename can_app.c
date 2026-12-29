#include <stdint.h>

#include "can_stm32.h"

#include "can_app.h"

void can1_init(void)
{
    CAN_STM32_init(FDCAN1, 250000);
    CAN_STM32_setFilterMask(0, 0x80000000, 0x800000FF);
    CAN_STM32_setFilterMask(1, 0x8000abeb, 0x8000FFFF);
    CAN_STM32_setFilterMask(2, 0x80110000, 0x80FF0000);
    CAN_STM32_start();
}
