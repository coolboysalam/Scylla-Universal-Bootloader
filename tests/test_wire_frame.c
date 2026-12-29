#include "wire_frame.h"
#include <assert.h>
#include <string.h>
int main(void){
    uint8_t req[528],rep[528],cmd;uint16_t seq;const uint8_t *p;size_t len;
    size_t n=scylla_wire_encode(req,sizeof req,1,123,0,0);
    assert(n==12);
    size_t r=scylla_wire_info(req,n,rep,sizeof rep);
    assert(scylla_wire_decode(rep,r,&cmd,&seq,&p,&len));
    assert(cmd==0x81 && seq==123 && p[0]==0 && len>1);
    req[4]^=1;assert(!scylla_wire_info(req,n,rep,sizeof rep));
    n=scylla_wire_encode(req,sizeof req,6,9,0,0);
    r=scylla_wire_info(req,n,rep,sizeof rep);
    assert(scylla_wire_decode(rep,r,&cmd,&seq,&p,&len));
    assert(cmd==0x86 && len==1 && p[0]==1);
    assert(!scylla_wire_encode(req,sizeof req,1,0,rep,517));
    return 0;
}
