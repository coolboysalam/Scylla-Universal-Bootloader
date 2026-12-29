#include <stdint.h>
/* Link-only prototype. Intentionally no flash writes, pin changes, USB,
 * or application jump until board safety and image verification are implemented.
 * NOT FOR FLASHING. */
volatile uint32_t scylla_prototype_state;
void scylla_boot_entry(void) {
    scylla_prototype_state = 0x5343594cu;
    for (;;) __asm volatile ("wfi");
}
