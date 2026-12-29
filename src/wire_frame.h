#ifndef SCYLLA_WIRE_FRAME_H
#define SCYLLA_WIRE_FRAME_H
#include "boot_manager.h"
#define SCYLLA_WIRE_MAX_PAYLOAD 516u
#define SCYLLA_WIRE_MAX_FRAME 528u
/* SC, version, command, sequence LE16, length LE16, payload, CRC32 LE.
 * CRC covers the header and payload. The caller owns stream assembly. */
size_t scylla_wire_encode(uint8_t *out,size_t cap,uint8_t cmd,uint16_t seq,const uint8_t *payload,size_t n);
bool scylla_wire_decode(const uint8_t *frame,size_t n,uint8_t *cmd,uint16_t *seq,const uint8_t **payload,size_t *len);
/* Read-only experimental endpoint. No flash or UART side effects. */
size_t scylla_wire_info(const uint8_t *request,size_t n,uint8_t *reply,size_t cap);
#endif
