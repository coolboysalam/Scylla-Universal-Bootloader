#include "boot_policy.h"
#include <assert.h>
int main(void){
    assert(scylla_boot_decide(0)==SCYLLA_STOP);
    for(unsigned i=0;i<128;i++){
        scylla_boot_conditions c={!!(i&1),!!(i&2),!!(i&4),!!(i&8),!!(i&16),!!(i&32),!!(i&64)};
        enum scylla_boot_action a=scylla_boot_decide(&c);
        if((i&5)!=5)assert(a==SCYLLA_STOP);
        else if(!(i&16)&&(i&96)==96)assert(a==SCYLLA_APPLICATION);
        else assert(a==((i&10)==10?SCYLLA_USB_RECOVERY:SCYLLA_STOP));
    }
    return 0;
}
