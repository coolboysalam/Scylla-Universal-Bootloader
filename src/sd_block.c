#include "sd_block.h"
#include "stm32h7xx_hal.h"
#include <string.h>
static SD_HandleTypeDef card;
static uint32_t sectors;
static bool ready;
/* Polling-only, read-only candidate. Caller supplies a running HAL tick,
 * configured PLLQ/PLL2R SDMMC kernel clock, and board recovery interlock.
 * Never call with IRQs masked; no SD DMA or card writes. */
bool scylla_sd_open(void){
    if(ready) return true;
    if(__get_PRIMASK() || __get_IPSR()) return false;
    uint32_t hz=HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SDMMC);
    if(hz<1000000u || hz>100000000u) return false;
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_SDMMC1_CLK_ENABLE();
    GPIO_InitTypeDef gpio={0};
    gpio.Mode=GPIO_MODE_AF_PP;
    gpio.Pull=GPIO_PULLUP;
    gpio.Speed=GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate=GPIO_AF12_SDIO1;
    gpio.Pin=GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11;
    HAL_GPIO_Init(GPIOC,&gpio);
    gpio.Pull=GPIO_NOPULL;gpio.Pin=GPIO_PIN_12;
    HAL_GPIO_Init(GPIOC,&gpio);
    gpio.Pull=GPIO_PULLUP;gpio.Pin=GPIO_PIN_2;
    HAL_GPIO_Init(GPIOD,&gpio);
    memset(&card,0,sizeof card);
    card.Instance=SDMMC1;
    card.Init.ClockEdge=SDMMC_CLOCK_EDGE_RISING;
    card.Init.ClockPowerSave=SDMMC_CLOCK_POWER_SAVE_DISABLE;
    card.Init.BusWide=SDMMC_BUS_WIDE_1B;
    card.Init.HardwareFlowControl=SDMMC_HARDWARE_FLOW_CONTROL_DISABLE;
    /* Conservative transfer clock <= 12 MHz. */
    card.Init.ClockDiv=(hz+23999999u)/24000000u;
    if(HAL_SD_Init(&card)!=HAL_OK){HAL_SD_DeInit(&card);return false;}
    HAL_SD_CardInfoTypeDef info;
    if(HAL_SD_GetCardInfo(&card,&info)!=HAL_OK || info.LogBlockSize!=512u || !info.LogBlockNbr){
        HAL_SD_DeInit(&card);return false;
    }
    sectors=info.LogBlockNbr;ready=true;return true;
}
bool scylla_sd_read(uint32_t lba,uint8_t out[512]){
    if(!ready || !out || lba>=sectors || __get_PRIMASK() || __get_IPSR()) return false;
    uint32_t block[128];
    if(HAL_SD_ReadBlocks(&card,(uint8_t *)block,lba,1,1000u)!=HAL_OK){scylla_sd_close();return false;}
    uint32_t start=HAL_GetTick();
    while(HAL_SD_GetCardState(&card)!=HAL_SD_CARD_TRANSFER){
        if(HAL_GetTick()-start>=1000u){scylla_sd_close();return false;}
    }
    memcpy(out,block,512);return true;
}
uint32_t scylla_sd_count(void){return ready?sectors:0;}
void scylla_sd_close(void){
    if(ready)HAL_SD_DeInit(&card);
    ready=false;sectors=0;
}

#ifdef SCYLLA_SD_STAGING
/* Writes are exclusively for a dedicated recovery SD card, not internal flash. */
bool scylla_sd_sync(void){
    if(!ready || __get_PRIMASK() || __get_IPSR())return false;
    uint32_t start=HAL_GetTick();
    while(HAL_SD_GetCardState(&card)!=HAL_SD_CARD_TRANSFER){
        if(HAL_GetTick()-start>=5000u){scylla_sd_close();return false;}
    }
    return true;
}
bool scylla_sd_write(uint32_t lba,const uint8_t in[512]){
    if(!ready || !in || lba>=sectors || __get_PRIMASK() || __get_IPSR())return false;
    uint32_t block[128];memcpy(block,in,512);
    if(HAL_SD_WriteBlocks(&card,(uint8_t *)block,lba,1,5000u)!=HAL_OK){scylla_sd_close();return false;}
    return scylla_sd_sync();
}
#endif
