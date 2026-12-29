#ifndef SCYLLA_TRANSFER_CHECK_H
#define SCYLLA_TRANSFER_CHECK_H
#include "update_protocol.h"
typedef struct {
    scylla_session session;
    uint32_t crc;
    uint8_t vectors[8];
    bool complete;
} scylla_transfer_check;
/* Dry-run only. Discards image bytes, retains CRC and vector words.
 * Not a staging backend and never authorizes COMMIT. */
void scylla_transfer_reset(scylla_transfer_check *t);
enum scylla_reply scylla_transfer_check_command(scylla_transfer_check *t,enum scylla_command cmd,const uint8_t *p,size_t n);
#endif
