#include "esp_bridge.h"
/* Portable queue. All calls must be serialized by the transport owner.
 * USB callbacks must not race the polling loop. No hardware writes. */
bool scylla_bridge_enqueue(scylla_bridge_queue *q,const uint8_t *data,size_t len) {
    if (!q || (!data && len) || len > SCYLLA_BRIDGE_CAPACITY-q->used) return false;
    for(size_t i=0;i<len;i++) {
        q->bytes[q->write_pos]=data[i];
        q->write_pos=(q->write_pos+1u)%SCYLLA_BRIDGE_CAPACITY;
    }
    q->used+=len;
    return true;
}
size_t scylla_bridge_peek(const scylla_bridge_queue *q,uint8_t *out,size_t cap) {
    if (!q || !out) return 0;
    size_t n=q->used<cap?q->used:cap;
    for(size_t i=0;i<n;i++) out[i]=q->bytes[(q->read_pos+i)%SCYLLA_BRIDGE_CAPACITY];
    return n;
}
bool scylla_bridge_consume(scylla_bridge_queue *q,size_t len) {
    if (!q || len>q->used) return false;
    q->read_pos=(q->read_pos+len)%SCYLLA_BRIDGE_CAPACITY;
    q->used-=len;
    return true;
}
