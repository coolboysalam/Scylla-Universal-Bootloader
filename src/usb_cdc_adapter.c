#include "usb_cdc_adapter.h"
#include "wire_frame.h"
#include "stm32h723xx.h"
#include <string.h>

/* Read-only control endpoint. ESP bridge remains separately compiled;
 * switching into raw UART mode requires a future explicit interlock. */
static USBD_HandleTypeDef *dev;
static uint8_t rx_packet[64] __attribute__((aligned(4)));
static uint8_t request[SCYLLA_WIRE_MAX_FRAME],reply[SCYLLA_WIRE_MAX_FRAME];
static size_t used,expected,reply_len,packet_len;
static volatile bool active,paused,tx_busy,fault;
static uint8_t line[7]={0x00,0xc2,0x01,0x00,0,0,8};

static int8_t cdc_init(void){
    used=expected=reply_len=packet_len=0;
    paused=tx_busy=fault=false;
    active=USBD_CDC_SetRxBuffer(dev,rx_packet)==USBD_OK;
    return active?USBD_OK:USBD_FAIL;
}
static int8_t cdc_deinit(void){active=false;return USBD_OK;}
static int8_t cdc_control(uint8_t cmd,uint8_t *p,uint16_t n){
    if(cmd==CDC_SET_LINE_CODING){
        if(!p || n!=7 || p[4]!=0 || p[5]!=0 || p[6]!=8)return USBD_FAIL;
        memcpy(line,p,7);
    }else if(cmd==CDC_GET_LINE_CODING){
        if(!p || n!=7)return USBD_FAIL;
        memcpy(p,line,7);
    }
    return USBD_OK;
}
static int8_t cdc_receive(uint8_t *p,uint32_t *n){
    if(!active || paused || !p || !n || *n>64){fault=true;return USBD_FAIL;}
    if(p!=rx_packet)memcpy(rx_packet,p,*n);
    packet_len=*n;paused=true;return USBD_OK;
}
static int8_t cdc_tx_complete(uint8_t *p,uint32_t *n,uint8_t ep){
    (void)p;(void)n;(void)ep;
    tx_busy=false;reply_len=0;return USBD_OK;
}
static USBD_CDC_ItfTypeDef iface={cdc_init,cdc_deinit,cdc_control,cdc_receive,cdc_tx_complete};
bool scylla_cdc_attach(USBD_HandleTypeDef *device){
    if(!device)return false;
    dev=device;return USBD_CDC_RegisterInterface(dev,&iface)==USBD_OK;
}
void scylla_cdc_service(void){
    uint32_t mask=__get_PRIMASK();__disable_irq();
    if(!active || fault || !dev || dev->dev_state!=USBD_STATE_CONFIGURED)goto done;
    if(paused && !tx_busy && !reply_len){
        for(size_t i=0;i<packet_len;i++){
            uint8_t b=rx_packet[i];
            if(used==0 && b!='S')continue;
            if(used==1 && b!='C'){used=b=='S'?1:0;continue;}
            if(used>=sizeof request){fault=true;break;}
            request[used++]=b;
            if(used==8){
                size_t len=(size_t)request[6]|((size_t)request[7]<<8);
                if(len>SCYLLA_WIRE_MAX_PAYLOAD || request[2]!=1){used=expected=0;continue;}
                expected=len+12;
            }
            if(expected && used==expected){
                reply_len=scylla_wire_info(request,used,reply,sizeof reply);
                used=expected=0;
                /* Stop-and-wait: host must wait for reply before next frame. */
                if(reply_len && i+1!=packet_len){fault=true;break;}
            }
        }
        packet_len=0;
    }
    if(!fault && reply_len && !tx_busy){
        if(USBD_CDC_SetTxBuffer(dev,reply,(uint32_t)reply_len)==USBD_OK &&
           USBD_CDC_TransmitPacket(dev)==USBD_OK)tx_busy=true;
    }
    if(!fault && paused && !tx_busy && !reply_len){
        if(USBD_CDC_SetRxBuffer(dev,rx_packet)==USBD_OK && USBD_CDC_ReceivePacket(dev)==USBD_OK)paused=false;
    }
done:
    __set_PRIMASK(mask);
}
