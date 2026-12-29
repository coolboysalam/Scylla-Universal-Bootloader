#include "stm32h7xx_hal.h"
/* Tick is usable only after SysTick has been configured and IRQ enabled.
 * This module is linked for validation, not active in the boot entry. */
void SysTick_Handler(void) { HAL_IncTick(); }
