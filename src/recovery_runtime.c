#include "stm32h7xx_hal.h"
#include "manifest_record.h"
#include "usb_cdc_adapter.h"
extern bool scylla_usb_board_prepare(void);
extern bool scylla_clock_prepare_sd(void);
extern bool scylla_usb_device_start(void);
extern bool scylla_try_launch(const scylla_image_manifest *,bool,bool);
#ifdef SCYLLA_GUARDED_BOOT
extern bool scylla_try_launch_committed(bool,bool);
#endif

/* Board integration must supply these inputs after electrical validation.
 * The current prototype never authorizes machine outputs or application launch.
 * Do not substitute a software flag for physical actuator isolation. */
typedef struct {
    bool recovery_requested;
    bool clean_reset_confirmed;
    bool bench_power_isolated;
    bool usb_identity_authorized;
} scylla_recovery_policy;

bool scylla_recovery_start(const scylla_recovery_policy *p,const uint8_t record[32]){
    if(!p || !p->bench_power_isolated || !p->clean_reset_confirmed)return false;
    #ifdef SCYLLA_GUARDED_BOOT
    (void)record;
    if(!p->recovery_requested)scylla_try_launch_committed(false,true);
    #else
    scylla_image_manifest m;
    if(!p->recovery_requested && record && scylla_record_decode(&m,record))
        scylla_try_launch(&m,false,true);
    #endif
    if(!p->usb_identity_authorized)return false;
    SCB->VTOR=0x08000000u;
    __DSB();__ISB();
    SystemCoreClockUpdate();
    if(HAL_Init()!=HAL_OK)return false;
    __enable_irq();
    #ifdef SCYLLA_SD_STAGING
    if(!scylla_clock_prepare_sd())return false;
    #endif
    if(!scylla_usb_board_prepare() || !scylla_usb_device_start())return false;
    NVIC_EnableIRQ(OTG_HS_IRQn);
    return true;
}
void scylla_recovery_poll(void){scylla_cdc_service();}
