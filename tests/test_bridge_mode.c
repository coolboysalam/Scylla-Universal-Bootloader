#include "bridge_mode.h"
#include <assert.h>
int main(void){
    scylla_bridge_mode s;
    uint8_t a[32],b[64],cmd;uint16_t seq;const uint8_t *p;size_t len;
    size_t n=scylla_wire_encode(a,sizeof a,9,7,0,0);
    scylla_mode_reset(&s,false);
    size_t r=scylla_mode_request(&s,a,n,b,sizeof b);
    assert(scylla_wire_decode(b,r,&cmd,&seq,&p,&len)&&p[0]==2&&s.mode==SCYLLA_CONTROL);
    scylla_mode_reset(&s,true);
    assert(!scylla_mode_request(&s,a,n,b,1)&&s.mode==SCYLLA_CONTROL);
    r=scylla_mode_request(&s,a,n,b,sizeof b);
    assert(scylla_wire_decode(b,r,&cmd,&seq,&p,&len)&&p[0]==0&&s.mode==SCYLLA_BRIDGE_PENDING);
    assert(scylla_mode_ack_sent(&s,true)&&s.mode==SCYLLA_RAW_BRIDGE);
    assert(!scylla_mode_request(&s,a,n,b,sizeof b));
    scylla_mode_reset(&s,true);
    assert(scylla_mode_request(&s,a,n,b,sizeof b));
    assert(!scylla_mode_ack_sent(&s,false)&&s.mode==SCYLLA_LINK_FAULT);
    scylla_mode_reset(&s,false);assert(s.mode==SCYLLA_CONTROL);
    return 0;
}
