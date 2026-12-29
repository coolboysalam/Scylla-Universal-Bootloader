#ifndef SCYLLA_CDC_TRANSPORT_H
#define SCYLLA_CDC_TRANSPORT_H
#include "esp_bridge.h"
/* Platform must serialize calls (including IRQ callbacks), and only enable
 * transport in recovery mode with actuators physically disconnected.
 * UART RX requires host pacing; ESP32 has no wired hardware flow control. */
typedef struct {
    scylla_bridge_queue to_uart, to_usb;
    uint8_t tx[64];
    size_t tx_pending;
    bool uart_overrun;
} scylla_cdc_transport;
typedef struct {
    bool (*uart_put)(uint8_t);
    bool (*uart_get)(uint8_t *);
    bool (*usb_submit)(uint8_t *,size_t);
} scylla_cdc_ops;
bool scylla_cdc_rx(scylla_cdc_transport *t,const uint8_t *p,size_t n);
void scylla_cdc_poll(scylla_cdc_transport *t,const scylla_cdc_ops *ops);
bool scylla_cdc_tx_done(scylla_cdc_transport *t);
#endif
