#include "cdc_transport.h"
bool scylla_cdc_rx(scylla_cdc_transport *t,const uint8_t *p,size_t n) {
    return t && n<=64u && scylla_bridge_enqueue(&t->to_uart,p,n);
}
void scylla_cdc_poll(scylla_cdc_transport *t,const scylla_cdc_ops *ops) {
    if (!t || !ops || !ops->uart_put || !ops->uart_get || !ops->usb_submit) return;
    uint8_t b;
    for (unsigned i=0;i<64u;i++) {
        if (scylla_bridge_peek(&t->to_uart,&b,1u)!=1u || !ops->uart_put(b)) break;
        scylla_bridge_consume(&t->to_uart,1u);
    }
    for (unsigned i=0;i<64u;i++) {
        if (!ops->uart_get(&b)) break;
        if (!scylla_bridge_enqueue(&t->to_usb,&b,1u)) t->uart_overrun=true;
    }
    if (!t->tx_pending) {
        size_t n=scylla_bridge_peek(&t->to_usb,t->tx,sizeof t->tx);
        if (n) {
            t->tx_pending=n;
            if (!ops->usb_submit(t->tx,n)) t->tx_pending=0;
        }
    }
}
bool scylla_cdc_tx_done(scylla_cdc_transport *t) {
    if (!t || !t->tx_pending) return false;
    bool ok=scylla_bridge_consume(&t->to_usb,t->tx_pending);
    t->tx_pending=0;
    return ok;
}
