#include "manifest_record.h"
#include "stm32h723xx.h"
#ifdef SCYLLA_GUARDED_BOOT
#include "flash_guard.h"
#include "stream_update.h"
#include <string.h>
#endif
extern void scylla_app_handoff(uint32_t msp,uint32_t pc) __attribute__((noreturn));

static bool clean_entry(bool recovery_requested,bool clean_reset_confirmed){
    return clean_reset_confirmed && !recovery_requested && __get_IPSR()==0u &&
           __get_CONTROL()==0u && __get_PRIMASK()==1u &&
           !(SysTick->CTRL&SysTick_CTRL_ENABLE_Msk) &&
           !(SCB->CCR&(SCB_CCR_DC_Msk|SCB_CCR_IC_Msk));
}
#ifdef SCYLLA_GUARDED_BOOT
static bool read_app(void *ctx,uint32_t offset,uint8_t *p,size_t n){
    (void)ctx;
    uint8_t block[512];
    if(!p || !n || n>sizeof block || (offset&3u) ||
       offset>SCYLLA_IMAGE_MAX || n>SCYLLA_IMAGE_MAX-offset)return false;
    size_t aligned=(n+3u)&~(size_t)3u;
    if(!scylla_flash_guard_read(SCYLLA_APP_BASE+offset,block,aligned))return false;
    memcpy(p,block,n);return true;
}
bool scylla_try_launch_committed(bool recovery_requested,bool clean_reset_confirmed){
    if(!clean_entry(recovery_requested,clean_reset_confirmed))return false;
    uint8_t record[32];
    scylla_image_manifest m;
    if(!scylla_flash_guard_read(SCYLLA_RECORD_ADDRESS,record,sizeof record) ||
       !scylla_record_decode(&m,record))return false;
    scylla_image_reader reader={0,m.length,read_app};
    if(!scylla_stream_verify(&reader,&m))return false;
    uint32_t vectors[2];
    if(!scylla_flash_guard_read(SCYLLA_APP_BASE,(uint8_t *)vectors,sizeof vectors) ||
       !scylla_vectors_valid(vectors[0],vectors[1],m.length))return false;
    scylla_app_handoff(vectors[0],vectors[1]);
}
#endif
/* Legacy integration path. Production startup must use the guarded record path. */
bool scylla_try_launch(const scylla_image_manifest *manifest,bool recovery_requested,bool clean_reset_confirmed){
#ifdef SCYLLA_GUARDED_BOOT
    (void)manifest;
    return scylla_try_launch_committed(recovery_requested,clean_reset_confirmed);
#else
    if(!clean_entry(recovery_requested,clean_reset_confirmed))return false;
    const uint8_t *image=(const uint8_t *)SCYLLA_APP_BASE;
    if(!scylla_image_verify(manifest,image,SCYLLA_APP_END-SCYLLA_APP_BASE))return false;
    const volatile uint32_t *vectors=(const volatile uint32_t *)SCYLLA_APP_BASE;
    scylla_app_handoff(vectors[0],vectors[1]);
#endif
}
