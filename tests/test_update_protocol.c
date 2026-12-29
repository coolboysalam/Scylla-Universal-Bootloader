#include "update_protocol.h"
#include <assert.h>
#include <string.h>
static uint8_t stage[8];
static unsigned commits;
static bool begin(uint32_t n){return n==8;}
static bool write(uint32_t off,const uint8_t *p,size_t n){memcpy(stage+off,p,n);return true;}
static bool verify(const scylla_image_manifest *m){return scylla_image_verify(m,stage,sizeof stage);}
static bool commit(const scylla_image_manifest *m){if(!verify(m))return false;commits++;return true;}
int main(void){
    scylla_session s={0};
    scylla_stage_ops o={begin,write,verify,commit,0};
    uint8_t data[13]={0,0,0,0,0,0,2,0x20,9,0,2,8,0};
    /* Reset handler must point within the image: use 12-byte image below
       for positive flow via a mock verifier in a separate test. */
    uint8_t hdr[8]={8};
    assert(scylla_dispatch(&s,&o,SCYLLA_COMMIT,0,0)==SCYLLA_BAD_STATE);
    assert(scylla_dispatch(&s,&o,SCYLLA_BEGIN,hdr,8)==SCYLLA_ACK);
    assert(scylla_dispatch(&s,&o,SCYLLA_VERIFY,0,0)==SCYLLA_BAD_STATE);
    assert(scylla_dispatch(&s,&o,SCYLLA_WRITE,data,13)==SCYLLA_BAD_LENGTH);
    assert(scylla_dispatch(&s,&o,SCYLLA_WRITE,data,12)==SCYLLA_ACK);
    assert(scylla_dispatch(&s,&o,SCYLLA_WRITE,data,12)==SCYLLA_BAD_LENGTH);
    assert(scylla_dispatch(&s,&o,SCYLLA_VERIFY,0,0)==SCYLLA_IO_ERROR);
    assert(s.phase==SCYLLA_FAILED && commits==0);
    assert(scylla_dispatch(&s,&o,SCYLLA_ABORT,0,0)==SCYLLA_ACK);
    assert(s.phase==SCYLLA_IDLE);
    return 0;
}
