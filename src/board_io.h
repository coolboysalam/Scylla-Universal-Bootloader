#ifndef SCYLLA_BOARD_IO_H
#define SCYLLA_BOARD_IO_H
#include <stdbool.h>
#include <stdint.h>
/* Reset-state prototype; motor and spindle power MUST be disconnected.
 * These functions are not called by the link-only startup prototype. */
bool scylla_prepare_usb_clock(uint32_t timeout);
bool scylla_uart2_init(uint32_t baud, uint32_t timeout);
bool scylla_uart2_write(uint8_t byte, uint32_t timeout);
bool scylla_uart2_read(uint8_t *byte, uint32_t timeout);
void scylla_esp_boot_release(void);
void scylla_esp_boot_low(void);
bool scylla_uart2_error(void);
void scylla_uart2_close(void);
#endif
