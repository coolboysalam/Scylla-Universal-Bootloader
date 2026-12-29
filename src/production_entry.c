#include "production_entry.h"
#include "usb_cdc_adapter.h"
#include "stm32h7xx_hal.h"
volatile uint32_t scylla_production_state;
__attribute__((weak))
bool scylla_production_board_policy(scylla_recovery_policy *p,
    const scylla_update_ops **ops,bool (**authorize)(void)){
    (void)p;(void)ops;(void)authorize;return false;
}
void scylla_boot_entry(void){
    scylla_recovery_policy p={0};
    const scylla_update_ops *ops=0;
    bool (*authorize)(void)=0;
    scylla_production_state=1;
    SCB->VTOR=0x08000000u;
    __DSB();__ISB();
    if(!scylla_production_board_policy(&p,&ops,&authorize))goto stop;
    if(!p.clean_reset_confirmed || !p.electrical_checks_passed)goto stop;
#ifdef SCYLLA_SD_STAGING
    if(p.recovery_requested && p.bench_power_isolated && ops && authorize &&
       !scylla_cdc_configure_install(ops,authorize))goto stop;
#endif
    scylla_production_state=2;
    if(!scylla_recovery_start(&p,0))goto stop;
    scylla_production_state=3;
    for(;;)scylla_recovery_poll();
stop:
    scylla_production_state=0xff;
    __disable_irq();
    for(;;)__WFI();
}
