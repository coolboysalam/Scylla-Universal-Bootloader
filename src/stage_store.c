#include "stage_store.h"
static bool read_at(void *ctx,uint32_t offset,uint8_t *p,size_t n){
    scylla_stage_store *s=ctx;
    return s->active && !s->failed && offset<=s->received && n<=s->received-offset &&
           s->media->read(s->media->context,offset,p,n);
}
bool scylla_stage_start(scylla_stage_store *s,const scylla_stage_media *m,const scylla_image_manifest *image){
    uint8_t record[32];
    if(!s || s->active || !m || !m->create || !m->write || !m->sync || !m->read || !m->discard ||
       !scylla_record_encode(record,image))return false;
    *s=(scylla_stage_store){.media=m,.manifest=*image,.active=true};
    if(!m->create(m->context,image->length)){s->failed=true;return false;}
    return true;
}
bool scylla_stage_append(scylla_stage_store *s,uint32_t offset,const uint8_t *p,size_t n){
    if(!s || !s->active || s->failed || s->verified || !p || !n || n>512 ||
       offset!=s->received || n>s->manifest.length-s->received)return false;
    if(!s->media->write(s->media->context,offset,p,n)){s->failed=true;return false;}
    s->received+=(uint32_t)n;return true;
}
bool scylla_stage_seal(scylla_stage_store *s){
    if(!s || !s->active || s->failed || s->verified || s->received!=s->manifest.length)return false;
    scylla_image_reader r={s,s->received,read_at};
    if(!s->media->sync(s->media->context) || !scylla_stream_verify(&r,&s->manifest)){
        s->failed=true;return false;
    }
    s->verified=true;return true;
}
void scylla_stage_cancel(scylla_stage_store *s){
    if(!s)return;
    if(s->active)s->media->discard(s->media->context);
    *s=(scylla_stage_store){0};
}

bool scylla_stage_install(scylla_stage_store *s,const scylla_update_ops *ops,bool authorized){
    if(!authorized || !s || !s->active || s->failed || !s->verified || !ops)return false;
    scylla_image_reader r={s,s->received,read_at};
    /* stream_update revalidates the full file before any erase. */
    if(!s->media->sync(s->media->context) || !scylla_stream_update(ops,&r,&s->manifest)){
        s->failed=true;return false;
    }
    /* Prevent a second installation from the same authorization. */
    s->verified=false;
    return true;
}
