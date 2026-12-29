#include "esp_bridge.h"
#include <assert.h>
#include <string.h>
int main(void) {
    scylla_bridge_queue q={0};
    uint8_t in[512],out[512];
    for(size_t i=0;i<512;i++) in[i]=(uint8_t)i;
    assert(scylla_bridge_enqueue(&q,in,512));
    assert(!scylla_bridge_enqueue(&q,in,1));
    assert(scylla_bridge_peek(&q,out,512)==512);
    assert(memcmp(in,out,512)==0);
    assert(scylla_bridge_consume(&q,500));
    assert(scylla_bridge_enqueue(&q,in,500));
    assert(scylla_bridge_peek(&q,out,512)==512);
    assert(memcmp(out,in+500,12)==0);
    assert(memcmp(out+12,in,500)==0);
    assert(!scylla_bridge_consume(&q,513));
    assert(scylla_bridge_consume(&q,512));
    assert(scylla_bridge_peek(&q,out,512)==0);
    return 0;
}
