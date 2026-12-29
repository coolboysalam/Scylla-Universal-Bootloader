#include "wire_frame.h"
#include <string.h>
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
size_t scylla_wire_encode(uint8_t *o,size_t cap,uint8_t cmd,uint16_t seq,const uint8_t *p,size_t n){
    if(!o || (!p && n) || n>SCYLLA_WIRE_MAX_PAYLOAD || cap<n+12)return 0;
    o[0]='S';o[1]='C';o[2]=1;o[3]=cmd;o[4]=(uint8_t)seq;o[5]=(uint8_t)(seq>>8);o[6]=(uint8_t)n;o[7]=(uint8_t)(n>>8);
    if(n)memcpy(o+8,p,n);
    uint32_t crc=scylla_crc32(o,n+8);
    for(unsigned i=0;i<4;i++)o[n+8+i]=(uint8_t)(crc>>(8*i));
    return n+12;
}
bool scylla_wire_decode(const uint8_t *f,size_t n,uint8_t *cmd,uint16_t *seq,const uint8_t **p,size_t *len){
    if(!f || !cmd || !seq || !p || !len || n<12 || f[0]!='S' || f[1]!='C' || f[2]!=1)return false;
    size_t k=(size_t)f[6]|((size_t)f[7]<<8);
    if(k>SCYLLA_WIRE_MAX_PAYLOAD || n!=k+12 || get32(f+k+8)!=scylla_crc32(f,k+8))return false;
    *cmd=f[3];*seq=(uint16_t)(f[4]|((uint16_t)f[5]<<8));*p=f+8;*len=k;return true;
}
size_t scylla_wire_info(const uint8_t *request,size_t n,uint8_t *reply,size_t cap){
    uint8_t cmd;uint16_t seq;const uint8_t *p;size_t len;
    if(!scylla_wire_decode(request,n,&cmd,&seq,&p,&len))return 0;
    if(cmd&0x80)return 0;
    static const uint8_t info[]="\x00" "SCYLLA-V1;STM32H723;EXPERIMENTAL;READ-ONLY";
    uint8_t error=cmd==1?3:1;
    if(cmd==1 && !len)return scylla_wire_encode(reply,cap,0x81,seq,info,sizeof info-1);
    return scylla_wire_encode(reply,cap,cmd|0x80,seq,&error,1);
}
