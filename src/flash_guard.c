#include "flash_guard.h"
#include "boot_manager.h"
#include "stm32h723xx.h"
extern bool scylla_guard_load(uint32_t address,uint32_t *out);
extern const uint8_t scylla_guard_fault_pc[],scylla_guard_fail_pc[];
static volatile bool armed;
static volatile uint32_t expected_address;
static void halt(void){__disable_irq();for(;;)__WFI();}
void scylla_guard_hardfault(uint32_t *frame){
    const uint32_t required=SCB_CFSR_PRECISERR_Msk|SCB_CFSR_BFARVALID_Msk;
    if(!armed || frame[6]!=((uint32_t)(uintptr_t)scylla_guard_fault_pc&~1u) ||
       frame[0]!=expected_address || SCB->CFSR!=required ||
       SCB->BFAR!=expected_address || SCB->HFSR!=SCB_HFSR_FORCED_Msk ||
       !(FLASH->SR1&FLASH_SR_DBECCERR))halt();
    /* Never resume the faulting load; return false through its own exit. */
    FLASH->CCR1=FLASH_CCR_CLR_DBECCERR;
    SCB->CFSR=required;SCB->HFSR=SCB_HFSR_FORCED_Msk;
    armed=false;
    frame[6]=(uint32_t)(uintptr_t)scylla_guard_fail_pc&~1u;
    __DSB();__ISB();
}
bool scylla_flash_guard_read(uint32_t address,uint8_t *out,size_t length){
    if(!out || !length || (address&3u) || (length&3u) ||
       address<SCYLLA_APP_BASE || address>=SCYLLA_APP_END ||
       length>SCYLLA_APP_END-address || __get_IPSR() || !__get_PRIMASK() ||
       __get_CONTROL()!=0 || (SCB->CCR&(SCB_CCR_DC_Msk|SCB_CCR_IC_Msk)) ||
       SCB->CFSR || SCB->HFSR || armed)return false;
    if(FLASH->SR1&FLASH_SR_DBECCERR)return false;
    for(size_t i=0;i<length;i+=4){
        uint32_t word;
        expected_address=address+(uint32_t)i;
        armed=true;__DMB();
        bool ok=scylla_guard_load(expected_address,&word);
        armed=false;__DMB();
        if(!ok || (FLASH->SR1&FLASH_SR_DBECCERR))return false;
        for(unsigned j=0;j<4;j++)out[i+j]=(uint8_t)(word>>(8*j));
    }
    return true;
}
