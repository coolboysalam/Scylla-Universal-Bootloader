#include "usb_cdc_adapter.h"
#include "cdc_transport.h"
#include "board_io.h"
#include "stm32h723xx.h"

static USBD_HandleTypeDef *dev;
static scylla_cdc_transport bridge;
static uint8_t rx_packet[64] __attribute__((aligned(4)));
static uint8_t line[7]={0x00,0xc2,0x01,0x00,0,0,8};
static volatile bool active, rx_paused, fault;
static volatile uint32_t requested_baud;

static bool uart_put(uint8_t b) { return scylla_uart2_write(b,1); }
static bool uart_get(uint8_t *b) { return scylla_uart2_read(b,1); }
static bool usb_submit(uint8_t *p,size_t n) {
    if (USBD_CDC_SetTxBuffer(dev,p,(uint32_t)n)!=USBD_OK) return false;
    return USBD_CDC_TransmitPacket(dev)==USBD_OK;
}
static const scylla_cdc_ops ops={uart_put,uart_get,usb_submit};

static int8_t cdc_init(void) {
    memset(&bridge,0,sizeof bridge);
    rx_paused=false; fault=false;
    requested_baud=115200;
    active=USBD_CDC_SetRxBuffer(dev,rx_packet)==USBD_OK;
    return active?USBD_OK:USBD_FAIL;
}
static int8_t cdc_deinit(void) { active=false; return USBD_OK; }
static int8_t cdc_control(uint8_t cmd,uint8_t *p,uint16_t n) {
    if (cmd==CDC_SET_LINE_CODING) {
        if (!p || n!=7 || p[4]!=0 || p[5]!=0 || p[6]!=8) return USBD_FAIL;
        uint32_t baud=(uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
        if(baud<9600 || baud>921600) return USBD_FAIL;
        memcpy(line,p,7); requested_baud=baud;
    } else if (cmd==CDC_GET_LINE_CODING) {
        if (!p || n!=7) return USBD_FAIL;
        memcpy(p,line,7);
    }
    /* DTR/RTS deliberately not mapped to unverified reset circuitry. */
    return USBD_OK;
}
static int8_t cdc_receive(uint8_t *p,uint32_t *n) {
    if (!active || !n || !scylla_cdc_rx(&bridge,p,*n)) {
        fault=true; return USBD_FAIL;
    }
    rx_paused=true;
    return USBD_OK; /* foreground rearms endpoint after space becomes available */
}
static int8_t cdc_tx_complete(uint8_t *p,uint32_t *n,uint8_t ep) {
    (void)p;(void)n;(void)ep;
    if (!scylla_cdc_tx_done(&bridge)) fault=true;
    return USBD_OK;
}
static USBD_CDC_ItfTypeDef iface={
    cdc_init,cdc_deinit,cdc_control,cdc_receive,cdc_tx_complete
};
bool scylla_cdc_attach(USBD_HandleTypeDef *device) {
    if (!device) return false;
    dev=device;
    return USBD_CDC_RegisterInterface(dev,&iface)==USBD_OK;
}
void scylla_cdc_service(void) {
    /* Call only from foreground. Serialize access with USB interrupt callbacks. */
    uint32_t mask=__get_PRIMASK();
    __disable_irq();
    if (active && !fault && dev->dev_state==USBD_STATE_CONFIGURED) {
        if (requested_baud && !bridge.to_uart.used && !bridge.tx_pending) {
            if (!scylla_uart2_init(requested_baud,10000)) fault=true;
            else requested_baud=0;
        }
        if (!fault && !requested_baud) {
            scylla_cdc_poll(&bridge,&ops);
            if (bridge.uart_overrun) fault=true;
            if (!fault && rx_paused && SCYLLA_BRIDGE_CAPACITY-bridge.to_uart.used>=64) {
                if (USBD_CDC_SetRxBuffer(dev,rx_packet)==USBD_OK &&
                    USBD_CDC_ReceivePacket(dev)==USBD_OK) rx_paused=false;
            }
        }
    }
    __set_PRIMASK(mask);
}
