#include "stream_update.h"
#include <string.h>
#define SECTOR 0x20000u
#define LAST_SECTOR (SCYLLA_APP_END-SECTOR)
static uint32_t le32(const uint8_t *p){
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static uint32_t crc_step(uint32_t crc,const uint8_t *p,size_t n){
    while(n--){
        crc^=*p++;
        for(unsigned i=0;i<8;i++)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));
    }
    return crc;
}
bool scylla_stream_verify(const scylla_image_reader *r,const scylla_image_manifest *m){
    uint8_t buffer[512],record[32];
    if(!r || !r->read || !scylla_record_encode(record,m) || r->length!=m->length) return false;
    uint32_t crc=0xffffffffu;
    for(uint32_t off=0;off<m->length;){
        size_t n=m->length-off;if(n>sizeof buffer)n=sizeof buffer;
        if(!r->read(r->context,off,buffer,n))return false;
        if(!off && !scylla_vectors_valid(le32(buffer),le32(buffer+4),m->length))return false;
        crc=crc_step(crc,buffer,n);off+=(uint32_t)n;
    }
    return ~crc==m->crc32;
}
bool scylla_stream_update(const scylla_update_ops *o,const scylla_image_reader *r,const scylla_image_manifest *m){
    uint8_t buffer[512],word[32],record[32];
    if(!o || !o->erase || !o->program || !o->view ||
       !scylla_record_encode(record,m) || !scylla_stream_verify(r,m))return false;
    if(!o->erase(LAST_SECTOR))return false;
    for(uint32_t a=SCYLLA_APP_BASE;a<LAST_SECTOR;a+=SECTOR)if(!o->erase(a))return false;
    for(uint32_t off=0;off<m->length;){
        size_t n=m->length-off;if(n>sizeof buffer)n=sizeof buffer;
        if(!r->read(r->context,off,buffer,n))return false;
        for(size_t i=0;i<n;i+=32){
            size_t k=n-i;if(k>32)k=32;
            memset(word,0xff,sizeof word);memcpy(word,buffer+i,k);
            if(!o->program(SCYLLA_APP_BASE+off+(uint32_t)i,word))return false;
        }
        off+=(uint32_t)n;
    }
    if(!scylla_image_verify(m,o->view(SCYLLA_APP_BASE,m->length),m->length))return false;
    if(!o->program(SCYLLA_RECORD_ADDRESS,record))return false;
    const uint8_t *p=o->view(SCYLLA_RECORD_ADDRESS,32);
    scylla_image_manifest check;
    return p && !memcmp(p,record,32) && scylla_record_decode(&check,p);
}
