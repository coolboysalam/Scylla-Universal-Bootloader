#include "transfer_check.h"
#include <string.h>
static uint32_t le(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
void scylla_transfer_reset(scylla_transfer_check *t){if(t){memset(t,0,sizeof *t);t->crc=0xffffffffu;}}
enum scylla_reply scylla_transfer_check_command(scylla_transfer_check *t,enum scylla_command cmd,const uint8_t *p,size_t n){
    if(!t || (!p && n))return SCYLLA_BAD_LENGTH;
    scylla_session *s=&t->session;
    switch(cmd){
    case SCYLLA_BEGIN:
        if(n!=8 || le(p)<8 || le(p)>SCYLLA_IMAGE_MAX)return SCYLLA_BAD_LENGTH;
        if(s->phase!=SCYLLA_IDLE)return SCYLLA_BAD_STATE;
        scylla_transfer_reset(t);
        s->manifest=(scylla_image_manifest){SCYLLA_MANIFEST_MAGIC,SCYLLA_MANIFEST_VERSION,SCYLLA_APP_BASE,le(p),le(p+4)};
        s->phase=SCYLLA_RECEIVING;return SCYLLA_ACK;
    case SCYLLA_WRITE:
        if(s->phase!=SCYLLA_RECEIVING)return SCYLLA_BAD_STATE;
        if(n<=4 || n>516 || le(p)!=s->received || n-4>s->manifest.length-s->received)return SCYLLA_BAD_LENGTH;
        for(size_t i=4;i<n;i++){
            if(s->received<8)t->vectors[s->received]=p[i];
            t->crc^=p[i];
            for(unsigned j=0;j<8;j++)t->crc=(t->crc>>1)^(0xedb88320u&(0u-(t->crc&1u)));
            s->received++;
        }
        return SCYLLA_ACK;
    case SCYLLA_VERIFY:
        if(n)return SCYLLA_BAD_LENGTH;
        if(s->phase!=SCYLLA_RECEIVING || s->received!=s->manifest.length)return SCYLLA_BAD_STATE;
        t->complete=(~t->crc==s->manifest.crc32 && scylla_vectors_valid(le(t->vectors),le(t->vectors+4),s->manifest.length));
        s->phase=t->complete?SCYLLA_VERIFIED:SCYLLA_FAILED;
        return t->complete?SCYLLA_ACK:SCYLLA_IO_ERROR;
    case SCYLLA_STATUS:return n?SCYLLA_BAD_LENGTH:SCYLLA_ACK;
    case SCYLLA_ABORT:if(n)return SCYLLA_BAD_LENGTH;scylla_transfer_reset(t);return SCYLLA_ACK;
    default:return SCYLLA_BAD_COMMAND;
    }
}
