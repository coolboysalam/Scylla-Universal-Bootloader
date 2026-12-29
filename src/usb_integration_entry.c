#include "stm32h7xx_hal.h"
#include "board_io.h"
#include "boot_policy.h"
#include "usb_cdc_adapter.h"
extern bool scylla_usb_board_prepare(void);
extern bool scylla_usb_device_start(void);
/* Link validation only: no USB or actuator outputs are enabled.
 * Integration entry deliberately stops until board-level electrical checks
 * and safe output initialization are validated. */
volatile uint32_t scylla_integration_state;
void scylla_boot_entry(void) {
    const scylla_boot_conditions unvalidated={0};
    scylla_integration_state=(uint32_t)scylla_boot_decide(&unvalidated);
    for (;;) __WFI();
}
/* Retained by linker for validating the complete USB call graph.
 * Do NOT call on the machine yet. */
bool scylla_usb_integration_probe(void) {
    if (!scylla_usb_board_prepare()) return false;
    return scylla_usb_device_start();
}
