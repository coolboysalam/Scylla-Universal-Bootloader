#include "stm32h7xx_hal.h"
#include <stdbool.h>
/* Reset-clock bench candidate; never retune a running application.
 * HAL tick must already be running. PLL source is shared by all PLLs. */
bool scylla_clock_prepare_sd(void){
    if(__get_PRIMASK() || __get_IPSR())return false;
    if((RCC->CR & (RCC_CR_PLL1ON|RCC_CR_PLL2ON|RCC_CR_PLL3ON|RCC_CR_HSIDIV_Msk)) ||
       !(RCC->CR & RCC_CR_HSIRDY) ||
       HAL_RCC_GetSysClockFreq()!=64000000u ||
       HAL_RCC_GetHCLKFreq()!=64000000u)return false;
    __HAL_RCC_PLL_PLLSOURCE_CONFIG(RCC_PLLSOURCE_HSI);
    RCC_PeriphCLKInitTypeDef p={0};
    p.PeriphClockSelection=RCC_PERIPHCLK_SDMMC;
    p.SdmmcClockSelection=RCC_SDMMCCLKSOURCE_PLL2;
    /* 64 MHz / 16 * 60 / 5 = 48 MHz. VCO 240 MHz. */
    p.PLL2.PLL2M=16;
    p.PLL2.PLL2N=60;
    p.PLL2.PLL2P=2;
    p.PLL2.PLL2Q=2;
    p.PLL2.PLL2R=5;
    p.PLL2.PLL2RGE=RCC_PLL2VCIRANGE_2;
    p.PLL2.PLL2VCOSEL=RCC_PLL2VCOWIDE;
    p.PLL2.PLL2FRACN=0;
    if(HAL_RCCEx_PeriphCLKConfig(&p)!=HAL_OK)return false;
    return HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SDMMC)==48000000u;
}
