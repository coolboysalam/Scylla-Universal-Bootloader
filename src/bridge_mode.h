#ifndef SCYLLA_BRIDGE_MODE_H
#define SCYLLA_BRIDGE_MODE_H
#include "wire_frame.h"
enum scylla_link_mode { SCYLLA_CONTROL, SCYLLA_BRIDGE_PENDING, SCYLLA_RAW_BRIDGE, SCYLLA_LINK_FAULT };
typedef struct { enum scylla_link_mode mode; bool authorized; } scylla_bridge_mode;
/* Authorization is supplied by the bench recovery caller, never the USB host.
 * ESP ROM entry is manual. No GPIO0 or reset changes in this module. */
void scylla_mode_reset(scylla_bridge_mode *s,bool authorized);
size_t scylla_mode_request(scylla_bridge_mode *s,const uint8_t *request,size_t n,uint8_t *reply,size_t cap);
bool scylla_mode_ack_sent(scylla_bridge_mode *s,bool uart_ready);
#endif
