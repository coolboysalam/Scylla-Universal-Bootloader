#include "stage_protocol.h"
static uint32_t le(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static enum scylla_reply fail(scylla_stage_protocol *s){s->phase=SCYLLA_FAILED;return SCYLLA_IO_ERROR;}
void scylla_stage_protocol_reset(scylla_stage_protocol *s){if(s){scylla_stage_cancel(&s->store);s->phase=SCYLLA_IDLE;}}
enum scylla_reply scylla_stage_command(scylla_stage_protocol *s,const scylla_stage_media *media,enum scylla_command cmd,const uint8_t *p,size_t n){
    if(!s || (!p && n))return SCYLLA_BAD_LENGTH;
    switch(cmd){
    case SCYLLA_BEGIN:{
        if(n!=8 || le(p)<8 || le(p)>SCYLLA_IMAGE_MAX)return SCYLLA_BAD_LENGTH;
        if(s->phase!=SCYLLA_IDLE)return SCYLLA_BAD_STATE;
        scylla_image_manifest m={SCYLLA_MANIFEST_MAGIC,SCYLLA_MANIFEST_VERSION,SCYLLA_APP_BASE,le(p),le(p+4)};
        if(!scylla_stage_start(&s->store,media,&m))return fail(s);
        s->phase=SCYLLA_RECEIVING;return SCYLLA_ACK;
    }
    case SCYLLA_WRITE:
        if(s->phase!=SCYLLA_RECEIVING)return SCYLLA_BAD_STATE;
        if(n<=4 || n>516 || le(p)!=s->store.received || n-4>s->store.manifest.length-s->store.received)return SCYLLA_BAD_LENGTH;
        return scylla_stage_append(&s->store,le(p),p+4,n-4)?SCYLLA_ACK:fail(s);
    case SCYLLA_VERIFY:
        if(n)return SCYLLA_BAD_LENGTH;
        if(s->phase!=SCYLLA_RECEIVING || s->store.received!=s->store.manifest.length)return SCYLLA_BAD_STATE;
        if(!scylla_stage_seal(&s->store))return fail(s);
        s->phase=SCYLLA_VERIFIED;return SCYLLA_ACK;
    case SCYLLA_STATUS:return n?SCYLLA_BAD_LENGTH:SCYLLA_ACK;
    case SCYLLA_ABORT:
        if(n)return SCYLLA_BAD_LENGTH;
        scylla_stage_protocol_reset(s);return SCYLLA_ACK;
    default:return SCYLLA_BAD_COMMAND;
    }
}

enum scylla_reply scylla_stage_commit(scylla_stage_protocol *s,const scylla_update_ops *ops,bool authorized){
    if(!s || !authorized || !ops || s->phase!=SCYLLA_VERIFIED)return SCYLLA_BAD_STATE;
    if(!scylla_stage_install(&s->store,ops,true))return fail(s);
    s->phase=SCYLLA_COMMITTED;return SCYLLA_ACK;
}
