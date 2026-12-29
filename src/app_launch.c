#include "image_manifest.h"
#include "stm32h723xx.h"

extern void scylla_app_handoff(uint32_t msp,uint32_t pc) __attribute__((noreturn));

/* Integration candidate only. Caller must supply a committed manifest,
 * verify board-safe reset conditions and call before initializing peripherals.
 * Deliberately not invoked by experimental boot entry. */
bool scylla_try_launch(const scylla_image_manifest *manifest,bool recovery_requested,bool clean_reset_confirmed) {
    if (!clean_reset_confirmed || recovery_requested || __get_IPSR()!=0u ||
        __get_CONTROL()!=0u || __get_PRIMASK()!=1u) return false;
    const uint8_t *image=(const uint8_t *)SCYLLA_APP_BASE;
    if (scylla_select_mode(recovery_requested,scylla_image_verify(manifest,image,SCYLLA_APP_END-SCYLLA_APP_BASE))!=SCYLLA_RUN_APP)
        return false;
    const volatile uint32_t *vectors=(const volatile uint32_t *)SCYLLA_APP_BASE;
    scylla_app_handoff(vectors[0],vectors[1]);
}
