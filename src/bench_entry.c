#include "stm32h7xx_hal.h"
#include "boot_policy.h"
#ifndef SCYLLA_BENCH_CONFIRMED
#error Explicit bench validation required
#endif
#if !defined(SCYLLA_CI_ONLY)
#if SCYLLA_USB_VID < 1 || SCYLLA_USB_VID > 65535 || SCYLLA_USB_PID < 1 || SCYLLA_USB_PID > 65535
#error Authorized nonzero USB identity required
#endif
#endif
_Static_assert(OTG_HS_IRQn == 77, "USB vector index mismatch");
extern bool scylla_bench_start(const scylla_boot_conditions *);
extern void scylla_bench_poll(void);
extern bool scylla_bench_read_sd(uint8_t out[512]);
volatile uint32_t scylla_bench_sd_result;
static uint8_t sector[512];
void scylla_boot_entry(void){
 #ifdef SCYLLA_CI_ONLY
    /* CI image is deliberately inert, regardless of attached hardware. */
    for(;;)__WFI();
 #else
    /* Build-time operator attestation, NOT a physical safety sensor.
     * Only for isolated, validated bench hardware. */
    const scylla_boot_conditions c={
        .electrical_checks_passed=true,.physical_isolation_confirmed=true,
        .clean_reset=true,.usb_identity_valid=true,.recovery_requested=true,
        .application_valid=false,.application_authorized=false};
    if(scylla_bench_start(&c)){
        scylla_bench_sd_result=scylla_bench_read_sd(sector)?1u:2u;
        for(;;)scylla_bench_poll();
    }
    for(;;)__WFI();
 #endif
}
