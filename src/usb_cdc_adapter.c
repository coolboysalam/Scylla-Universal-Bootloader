#include "usb_cdc_adapter.h"
#include "wire_frame.h"
#include "bridge_mode.h"
#include "transfer_check.h"
#ifdef SCYLLA_SD_STAGING
#include "stage_protocol.h"
#include "sd_stage.h"
static scylla_stage_protocol staging;
static volatile uint32_t usb_epoch;
static volatile bool stage_reset_pending;
#endif
#include "cdc_transport.h"
#include "board_io.h"
#include "stm32h723xx.h"
#include <string.h>

/* Bench-only raw bridge. Authorization defaults false and must be provided
 * by a validated local recovery policy before USB enumeration. */
static USBD_HandleTypeDef *dev;
static scylla_bridge_mode link;
static scylla_transfer_check check;
#ifdef SCYLLA_SD_STAGING
static const scylla_update_ops *install_ops;
static bool (*install_authorize)(void);
bool scylla_cdc_configure_install(const scylla_update_ops *ops,bool (*authorize)(void)){
    if(dev || !ops || !authorize || !ops->erase || !ops->program || !ops->view)return false;
    install_ops=ops;install_authorize=authorize;return true;
}
#endif
static size_t dispatch_frame(const uint8_t *f,size_t n,uint8_t *out,size_t cap){
    uint8_t cmd;uint16_t seq;const uint8_t *p;size_t len;
    if(!scylla_wire_decode(f,n,&cmd,&seq,&p,&len))return 0;
    if(cmd>=SCYLLA_STATUS && cmd<=SCYLLA_ABORT){
#ifdef SCYLLA_SD_STAGING
        uint8_t status;
        if(cmd==SCYLLA_COMMIT){
            if(len)status=SCYLLA_BAD_LENGTH;
            else if(staging.phase!=SCYLLA_VERIFIED || !install_ops || !install_authorize)status=SCYLLA_BAD_STATE;
            else status=(uint8_t)scylla_stage_commit(&staging,install_ops,install_authorize());
        }else status=(uint8_t)scylla_stage_command(&staging,scylla_sd_stage_media(),(enum scylla_command)cmd,p,len);
        uint8_t response[6]={status,(uint8_t)staging.phase,0,0,0,0};
        for(unsigned i=0;i<4;i++)response[i+2]=(uint8_t)(staging.store.received>>(i*8));
#else
        uint8_t status=(uint8_t)scylla_transfer_check_command(&check,(enum scylla_command)cmd,p,len);
        uint8_t response[6]={status,(uint8_t)check.session.phase,0,0,0,0};
        for(unsigned i=0;i<4;i++)response[i+2]=(uint8_t)(check.session.received>>(i*8));
#endif
        return scylla_wire_encode(out,cap,cmd|0x80,seq,response,sizeof response);
    }
#ifdef SCYLLA_SD_STAGING
    if(cmd==SCYLLA_ESP_BRIDGE && staging.phase!=SCYLLA_IDLE){
#else
    if(cmd==SCYLLA_ESP_BRIDGE && check.session.phase!=SCYLLA_IDLE){
#endif
        uint8_t status=SCYLLA_BAD_STATE;
        return scylla_wire_encode(out,cap,cmd|0x80,seq,&status,1);
    }
    return scylla_mode_request(&link,f,n,out,cap);
}
static scylla_cdc_transport bridge;
static bool bench_authorized, uart_started;
void scylla_cdc_authorize_bridge(bool authorized){
    if(!dev)bench_authorized=authorized;
}
static bool uart_put(uint8_t b){return scylla_uart2_write(b,1);}
static bool uart_get(uint8_t *b){return scylla_uart2_read(b,1);}
static bool submit(uint8_t *p,size_t n){
    return USBD_CDC_SetTxBuffer(dev,p,(uint32_t)n)==USBD_OK && USBD_CDC_TransmitPacket(dev)==USBD_OK;
}
static const scylla_cdc_ops bridge_ops={uart_put,uart_get,submit};
static uint8_t rx_packet[64] __attribute__((aligned(4)));
static uint8_t request[SCYLLA_WIRE_MAX_FRAME],reply[SCYLLA_WIRE_MAX_FRAME];
static size_t used,expected,reply_len,packet_len;
static volatile bool active,paused,tx_busy,fault;
static uint8_t line[7]={0x00,0xc2,0x01,0x00,0,0,8};

static int8_t cdc_init(void){
#ifdef SCYLLA_SD_STAGING
    usb_epoch++;stage_reset_pending=true;
#endif
    scylla_mode_reset(&link,bench_authorized);
    scylla_transfer_reset(&check);
    memset(&bridge,0,sizeof bridge);
    used=expected=reply_len=packet_len=0;
    paused=tx_busy=fault=false;
    active=USBD_CDC_SetRxBuffer(dev,rx_packet)==USBD_OK;
    return active?USBD_OK:USBD_FAIL;
}
static int8_t cdc_deinit(void){
#ifdef SCYLLA_SD_STAGING
    usb_epoch++;stage_reset_pending=true;
#endif
    active=false;
    scylla_transfer_reset(&check);
    if(uart_started){scylla_uart2_close();uart_started=false;}
    scylla_mode_reset(&link,false);bench_authorized=false;
    return USBD_OK;
}
static int8_t cdc_control(uint8_t cmd,uint8_t *p,uint16_t n){
    if(cmd==CDC_SET_LINE_CODING){
        if(!p || n!=7 || p[4]!=0 || p[5]!=0 || p[6]!=8)return USBD_FAIL;
        if(link.mode==SCYLLA_RAW_BRIDGE && (p[0]!=0 || p[1]!=0xc2 || p[2]!=1 || p[3]!=0))return USBD_FAIL;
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
    if(link.mode==SCYLLA_RAW_BRIDGE){if(!scylla_cdc_tx_done(&bridge))fault=true;return USBD_OK;}
    tx_busy=false;reply_len=0;return USBD_OK;
}
static USBD_CDC_ItfTypeDef iface={cdc_init,cdc_deinit,cdc_control,cdc_receive,cdc_tx_complete};
bool scylla_cdc_attach(USBD_HandleTypeDef *device){
    if(!device)return false;
    dev=device;return USBD_CDC_RegisterInterface(dev,&iface)==USBD_OK;
}
void scylla_cdc_service(void){
    uint32_t mask=__get_PRIMASK();
    if(mask || __get_IPSR())return;
    __disable_irq();
#ifdef SCYLLA_SD_STAGING
    if(stage_reset_pending){
        stage_reset_pending=false;
        __enable_irq();scylla_stage_protocol_reset(&staging);__disable_irq();
        if(stage_reset_pending)goto done;
    }
#endif
    if(!active || fault || !dev || dev->dev_state!=USBD_STATE_CONFIGURED)goto done;
    if(link.mode==SCYLLA_BRIDGE_PENDING && !tx_busy && !reply_len){
        uart_started=scylla_uart2_init(115200,10000);
        if(!scylla_mode_ack_sent(&link,uart_started))fault=true;
    }
    if(link.mode==SCYLLA_RAW_BRIDGE){
        if(paused && packet_len && SCYLLA_BRIDGE_CAPACITY-bridge.to_uart.used>=packet_len){
            if(!scylla_cdc_rx(&bridge,rx_packet,packet_len))fault=true;
            packet_len=0;
        }
        if(!fault)scylla_cdc_poll(&bridge,&bridge_ops);
        if(bridge.uart_overrun || scylla_uart2_error())fault=true;
        if(!fault && paused && !packet_len && SCYLLA_BRIDGE_CAPACITY-bridge.to_uart.used>=64){
            if(USBD_CDC_SetRxBuffer(dev,rx_packet)==USBD_OK && USBD_CDC_ReceivePacket(dev)==USBD_OK)paused=false;
        }
        goto done;
    }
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
#ifdef SCYLLA_SD_STAGING
                /* SD polling requires SysTick. No filesystem operation in ISR.
                   USB reset callbacks only flag deferred cleanup. */
                if(i+1!=packet_len){fault=true;break;}
                uint32_t epoch=usb_epoch;
                size_t frame_len=used;
                used=expected=0;
                __enable_irq();
                size_t result=dispatch_frame(request,frame_len,reply,sizeof reply);
                __disable_irq();
                if(epoch!=usb_epoch || stage_reset_pending || !active)goto done;
                reply_len=result;
#else
                reply_len=dispatch_frame(request,used,reply,sizeof reply);
#endif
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
    if(!fault && link.mode==SCYLLA_CONTROL && paused && !tx_busy && !reply_len){
        if(USBD_CDC_SetRxBuffer(dev,rx_packet)==USBD_OK && USBD_CDC_ReceivePacket(dev)==USBD_OK)paused=false;
    }
done:
 #ifdef SCYLLA_SD_STAGING
    if(fault && staging.phase!=SCYLLA_IDLE)stage_reset_pending=true;
 #endif
    if(fault && uart_started){scylla_uart2_close();uart_started=false;}
    __set_PRIMASK(mask);
}
