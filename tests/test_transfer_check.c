#include "transfer_check.h"
#include <assert.h>
#include <string.h>
static void put(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
int main(void){
    static uint8_t image[SCYLLA_IMAGE_MAX];
    scylla_transfer_check t;scylla_transfer_reset(&t);
    put(image,0x20020000);put(image+4,0x08020009);
    uint8_t header[8],packet[516];
    put(header,sizeof image);put(header+4,scylla_crc32(image,sizeof image));
    assert(scylla_transfer_check_command(&t,SCYLLA_BEGIN,header,8)==SCYLLA_ACK);
    assert(scylla_transfer_check_command(&t,SCYLLA_VERIFY,0,0)==SCYLLA_BAD_STATE);
    for(uint32_t off=0;off<sizeof image;){
        size_t n=sizeof image-off;if(n>512)n=512;
        put(packet,off);memcpy(packet+4,image+off,n);
        assert(scylla_transfer_check_command(&t,SCYLLA_WRITE,packet,n+4)==SCYLLA_ACK);
        assert(scylla_transfer_check_command(&t,SCYLLA_WRITE,packet,n+4)==SCYLLA_BAD_LENGTH);
        off+=(uint32_t)n;
    }
    assert(scylla_transfer_check_command(&t,SCYLLA_VERIFY,0,0)==SCYLLA_ACK && t.complete);
    assert(scylla_transfer_check_command(&t,SCYLLA_COMMIT,0,0)==SCYLLA_BAD_COMMAND);
    assert(scylla_transfer_check_command(&t,SCYLLA_ABORT,0,0)==SCYLLA_ACK);
    put(header,12);put(header+4,0);
    assert(scylla_transfer_check_command(&t,SCYLLA_BEGIN,header,8)==SCYLLA_ACK);
    put(packet,0);memcpy(packet+4,image,12);
    assert(scylla_transfer_check_command(&t,SCYLLA_WRITE,packet,16)==SCYLLA_ACK);
    assert(scylla_transfer_check_command(&t,SCYLLA_VERIFY,0,0)==SCYLLA_IO_ERROR);
    return 0;
}
