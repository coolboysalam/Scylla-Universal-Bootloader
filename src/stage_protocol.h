#ifndef SCYLLA_STAGE_PROTOCOL_H
#define SCYLLA_STAGE_PROTOCOL_H
#include "stage_store.h"
#include "update_protocol.h"
typedef struct {
    scylla_stage_store store;
    enum scylla_phase phase;
} scylla_stage_protocol;
/* Foreground only, interrupts enabled. Default dispatcher rejects COMMIT. */
enum scylla_reply scylla_stage_commit(scylla_stage_protocol *,const scylla_update_ops *,bool authorized);
enum scylla_reply scylla_stage_command(scylla_stage_protocol *,const scylla_stage_media *,enum scylla_command,const uint8_t *,size_t);
void scylla_stage_protocol_reset(scylla_stage_protocol *);
#endif
