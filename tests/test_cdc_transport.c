#include "cdc_transport.h"
#include <assert.h>
#include <string.h>
static uint8_t uart_sent[64], usb_sent[64];
static size_t uart_n, usb_n, rx_pos;
static bool uart_busy, usb_busy;
static bool put(uint8_t b) {
    if (uart_busy) return false;
    assert(uart_n<sizeof uart_sent); uart_sent[uart_n++]=b; return true;
}
static bool get(uint8_t *b) {
    if(rx_pos==3u) return false;
    *b=(uint8_t)(rx_pos++ + 10u); return true;
}
static bool submit(uint8_t *p,size_t n) {
    if(usb_busy) return false;
    memcpy(usb_sent,p,n); usb_n=n; return true;
}
int main(void) {
    scylla_cdc_transport t={0};
    scylla_cdc_ops ops={put,get,submit};
    uint8_t input[]={1,2,3};
    assert(scylla_cdc_rx(&t,input,3));
    assert(!scylla_cdc_rx(&t,input,65));
    uart_busy=true; usb_busy=true;
    scylla_cdc_poll(&t,&ops);
    assert(t.to_uart.used==3 && t.to_usb.used==3 && !t.tx_pending);
    uart_busy=false; usb_busy=false;
    scylla_cdc_poll(&t,&ops);
    assert(uart_n==3 && !memcmp(input,uart_sent,3));
    assert(usb_n==3 && usb_sent[0]==10 && usb_sent[2]==12);
    assert(t.to_usb.used==3 && t.tx_pending==3);
    assert(scylla_cdc_tx_done(&t));
    assert(!t.to_usb.used && !t.tx_pending);
    assert(!scylla_cdc_tx_done(&t));
    return 0;
}
