#ifndef SCYLLA_STAGE_STORE_H
#define SCYLLA_STAGE_STORE_H
#include "stream_update.h"
/* Serialized foreground operations only; never called from a USB ISR or
 * with interrupts masked. Backend owns temporary storage and sync semantics.
 * This module cannot write internal flash. */
typedef struct {
    void *context;
    bool (*create)(void *,uint32_t);
    bool (*write)(void *,uint32_t,const uint8_t *,size_t);
    bool (*sync)(void *);
    bool (*read)(void *,uint32_t,uint8_t *,size_t);
    void (*discard)(void *);
} scylla_stage_media;
typedef struct {
    const scylla_stage_media *media;
    scylla_image_manifest manifest;
    uint32_t received;
    bool active,verified,failed;
} scylla_stage_store;
bool scylla_stage_start(scylla_stage_store *,const scylla_stage_media *,const scylla_image_manifest *);
bool scylla_stage_append(scylla_stage_store *,uint32_t,const uint8_t *,size_t);
bool scylla_stage_seal(scylla_stage_store *);
/* Explicit authorization from board recovery policy; never inferred from USB. */
bool scylla_stage_install(scylla_stage_store *,const scylla_update_ops *,bool authorized);
void scylla_stage_cancel(scylla_stage_store *);
#endif
