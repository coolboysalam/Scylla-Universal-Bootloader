#ifndef SCYLLA_UPDATE_PROTOCOL_H
#define SCYLLA_UPDATE_PROTOCOL_H
#include "manifest_record.h"
#define SCYLLA_CHUNK_MAX 512u
enum scylla_command { SCYLLA_INFO=1, SCYLLA_STATUS, SCYLLA_BEGIN, SCYLLA_WRITE, SCYLLA_VERIFY, SCYLLA_COMMIT, SCYLLA_ABORT, SCYLLA_REBOOT, SCYLLA_ESP_BRIDGE };
enum scylla_phase { SCYLLA_IDLE, SCYLLA_RECEIVING, SCYLLA_VERIFIED, SCYLLA_COMMITTED, SCYLLA_FAILED };
enum scylla_reply { SCYLLA_ACK, SCYLLA_BAD_COMMAND, SCYLLA_BAD_STATE, SCYLLA_BAD_LENGTH, SCYLLA_IO_ERROR };
typedef struct {
    bool (*begin)(uint32_t length);
    bool (*write)(uint32_t offset,const uint8_t *data,size_t length);
    bool (*verify)(const scylla_image_manifest *m);
    bool (*commit)(const scylla_image_manifest *m);
    void (*discard)(void);
} scylla_stage_ops;
typedef struct {
    enum scylla_phase phase;
    uint32_t received;
    scylla_image_manifest manifest;
} scylla_session;
/* No USB framing or hardware side effects in this dispatcher.
 * All stage callbacks must be serialized, bounded and fail closed.
 * verify must freeze staged contents; commit must revalidate before erase.
 * A hardware recovery interlock must authorize all destructive callbacks. */
enum scylla_reply scylla_dispatch(scylla_session *s,const scylla_stage_ops *ops,enum scylla_command cmd,const uint8_t *p,size_t n);
#endif
