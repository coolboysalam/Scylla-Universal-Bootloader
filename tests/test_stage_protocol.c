#include "stage_protocol.h"
#include <assert.h>
#include <string.h>
static uint8_t bytes[12];
static bool created,discarded;
static uint8_t flash[SCYLLA_APP_END-SCYLLA_APP_BASE];
static unsigned erases;
static bool erase(uint32_t a){
    assert(a>=SCYLLA_APP_BASE && a<=SCYLLA_APP_END-0x20000u && !(a&0x1ffffu));
    memset(flash+a-SCYLLA_APP_BASE,0xff,0x20000u);erases++;return true;
}
static bool program(uint32_t a,const uint8_t p[32]){
    assert(a>=SCYLLA_APP_BASE && a<=SCYLLA_APP_END-32u && !(a&31u));
    memcpy(flash+a-SCYLLA_APP_BASE,p,32);return true;
}
static const uint8_t *view(uint32_t a,size_t n){
    if(a<SCYLLA_APP_BASE || a>=SCYLLA_APP_END || n>SCYLLA_APP_END-a)return 0;
    return flash+a-SCYLLA_APP_BASE;
}
static bool create(void *c,uint32_t n){(void)c;created=n==12;return created;}
static bool write_at(void *c,uint32_t o,const uint8_t *p,size_t n){(void)c;memcpy(bytes+o,p,n);return true;}
static bool sync_media(void *c){(void)c;return true;}
static bool read_at(void *c,uint32_t o,uint8_t *p,size_t n){(void)c;memcpy(p,bytes+o,n);return true;}
static void discard(void *c){(void)c;discarded=true;}
static void put(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
int main(void){
    scylla_stage_protocol s={0};
    scylla_stage_media m={0,create,write_at,sync_media,read_at,discard};
    uint8_t image[12]={0,0,2,0x20,9,0,2,8,1,2,3,4};
    uint8_t header[8],packet[16]={0};
    put(header,12);put(header+4,scylla_crc32(image,12));memcpy(packet+4,image,12);
    assert(scylla_stage_command(&s,&m,SCYLLA_BEGIN,header,8)==SCYLLA_ACK && created);
    assert(scylla_stage_command(&s,&m,SCYLLA_VERIFY,0,0)==SCYLLA_BAD_STATE);
    assert(scylla_stage_command(&s,&m,SCYLLA_WRITE,packet,16)==SCYLLA_ACK);
    assert(scylla_stage_command(&s,&m,SCYLLA_WRITE,packet,16)==SCYLLA_BAD_LENGTH);
    assert(scylla_stage_command(&s,&m,SCYLLA_VERIFY,0,0)==SCYLLA_ACK);
    assert(s.phase==SCYLLA_VERIFIED && s.store.verified);
    assert(scylla_stage_command(&s,&m,SCYLLA_COMMIT,0,0)==SCYLLA_BAD_COMMAND);
    scylla_update_ops ops={erase,program,view};
    assert(scylla_stage_commit(&s,&ops,false)==SCYLLA_BAD_STATE && erases==0);
    assert(scylla_stage_commit(&s,&ops,true)==SCYLLA_ACK && erases==6);
    assert(s.phase==SCYLLA_COMMITTED && !memcmp(flash,image,12));
    assert(scylla_stage_commit(&s,&ops,true)==SCYLLA_BAD_STATE && erases==6);
    assert(scylla_stage_command(&s,&m,SCYLLA_ABORT,0,0)==SCYLLA_ACK && discarded);
    assert(s.phase==SCYLLA_IDLE && !s.store.active);
    return 0;
}
