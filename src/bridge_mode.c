#include "bridge_mode.h"
void scylla_mode_reset(scylla_bridge_mode *s,bool authorized){
    if(s)*s=(scylla_bridge_mode){SCYLLA_CONTROL,authorized};
}
size_t scylla_mode_request(scylla_bridge_mode *s,const uint8_t *request,size_t n,uint8_t *reply,size_t cap){
    uint8_t cmd;uint16_t seq;const uint8_t *p;size_t len;
    if(!s || s->mode!=SCYLLA_CONTROL || !scylla_wire_decode(request,n,&cmd,&seq,&p,&len))return 0;
    if(cmd!=9)return scylla_wire_info(request,n,reply,cap);
    uint8_t status=!s->authorized?2:len?3:0;
    size_t r=scylla_wire_encode(reply,cap,0x89,seq,&status,1);
    if(r && !status)s->mode=SCYLLA_BRIDGE_PENDING;
    return r;
}
bool scylla_mode_ack_sent(scylla_bridge_mode *s,bool uart_ready){
    if(!s || s->mode!=SCYLLA_BRIDGE_PENDING)return false;
    s->mode=uart_ready?SCYLLA_RAW_BRIDGE:SCYLLA_LINK_FAULT;
    return uart_ready;
}
