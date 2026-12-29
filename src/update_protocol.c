#include "update_protocol.h"
static uint32_t get32(const uint8_t *p){
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static enum scylla_reply fail(scylla_session *s){
    s->phase=SCYLLA_FAILED;return SCYLLA_IO_ERROR;
}
enum scylla_reply scylla_dispatch(scylla_session *s,const scylla_stage_ops *o,enum scylla_command cmd,const uint8_t *p,size_t n){
    if(!s || !o || (!p && n)) return SCYLLA_BAD_LENGTH;
    switch(cmd){
    case SCYLLA_INFO: case SCYLLA_STATUS:
        return n?SCYLLA_BAD_LENGTH:SCYLLA_ACK;
    case SCYLLA_BEGIN:{
        if(n!=8) return SCYLLA_BAD_LENGTH;
        if(s->phase!=SCYLLA_IDLE) return SCYLLA_BAD_STATE;
        uint32_t len=get32(p);
        if(len<8 || len>SCYLLA_IMAGE_MAX) return SCYLLA_BAD_LENGTH;
        if(!o->begin || !o->begin(len)) return fail(s);
        s->manifest=(scylla_image_manifest){SCYLLA_MANIFEST_MAGIC,SCYLLA_MANIFEST_VERSION,SCYLLA_APP_BASE,len,get32(p+4)};
        s->received=0;s->phase=SCYLLA_RECEIVING;return SCYLLA_ACK;
    }
    case SCYLLA_WRITE:{
        if(s->phase!=SCYLLA_RECEIVING) return SCYLLA_BAD_STATE;
        if(n<=4 || n>4+SCYLLA_CHUNK_MAX || get32(p)!=s->received ||
           n-4>s->manifest.length-s->received) return SCYLLA_BAD_LENGTH;
        if(!o->write || !o->write(s->received,p+4,n-4)) return fail(s);
        s->received+=(uint32_t)(n-4);return SCYLLA_ACK;
    }
    case SCYLLA_VERIFY:
        if(n) return SCYLLA_BAD_LENGTH;
        if(s->phase!=SCYLLA_RECEIVING || s->received!=s->manifest.length) return SCYLLA_BAD_STATE;
        if(!o->verify || !o->verify(&s->manifest)) return fail(s);
        s->phase=SCYLLA_VERIFIED;return SCYLLA_ACK;
    case SCYLLA_COMMIT:
        if(n) return SCYLLA_BAD_LENGTH;
        if(s->phase!=SCYLLA_VERIFIED) return SCYLLA_BAD_STATE;
        if(!o->commit || !o->commit(&s->manifest)) return fail(s);
        s->phase=SCYLLA_COMMITTED;return SCYLLA_ACK;
    case SCYLLA_ABORT:
        if(n) return SCYLLA_BAD_LENGTH;
        if(s->phase==SCYLLA_COMMITTED) return SCYLLA_BAD_STATE;
        if(o->discard) o->discard();
        *s=(scylla_session){0};return SCYLLA_ACK;
    /* Reset and bridge mode switching intentionally not enabled. */
    case SCYLLA_REBOOT: case SCYLLA_ESP_BRIDGE: default:
        return SCYLLA_BAD_COMMAND;
    }
}
