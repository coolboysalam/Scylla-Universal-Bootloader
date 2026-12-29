#include "stm32h7xx_hal.h"
#include "boot_policy.h"
#include "usb_cdc_adapter.h"
#include "sd_block.h"
extern bool scylla_clock_prepare_sd(void);
extern bool scylla_usb_board_prepare(void);
extern bool scylla_usb_device_start(void);
/* Debugger-visible diagnostics, no flash writes or actuator GPIO changes.
 * Not called by the default link-only startup. */
volatile uint32_t scylla_bench_status;
bool scylla_bench_start(const scylla_boot_conditions *c){
    scylla_bench_status=1;
    if(scylla_boot_decide(c)!=SCYLLA_USB_RECOVERY)return false;
    if(__get_IPSR() || !__get_PRIMASK())return false;
    SCB->VTOR=0x08000000u;
    __DSB();__ISB();
    SystemCoreClockUpdate();
    if(SystemCoreClock!=64000000u || HAL_Init()!=HAL_OK)return false;
    __enable_irq();
    scylla_bench_status=2;
    if(!scylla_usb_board_prepare())return false;
    if(!scylla_usb_device_start())return false;
    NVIC_EnableIRQ(OTG_HS_IRQn);
    scylla_bench_status=3;
    return true;
}
void scylla_bench_poll(void){scylla_cdc_service();}
bool scylla_bench_read_sd(uint8_t out[512]){
    if(scylla_bench_status!=3 || !out)return false;
    /* Run before any USB traffic; synchronous polling can delay USB service. */
    if(!scylla_clock_prepare_sd() || !scylla_sd_open())return false;
    bool ok=scylla_sd_read(0,out);
    scylla_sd_close();
    return ok;
}
