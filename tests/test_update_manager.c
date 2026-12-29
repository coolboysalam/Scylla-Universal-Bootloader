#include "update_manager.h"
#include <assert.h>
#include <string.h>
#define SECTOR 0x20000u
static uint8_t flash[SCYLLA_APP_END-SCYLLA_APP_BASE];
static unsigned calls,fail_at;
static bool erase(uint32_t a) {
    assert(a>=SCYLLA_APP_BASE && a<=SCYLLA_APP_END-SECTOR && !(a&(SECTOR-1)));
    if(++calls==fail_at) return false;
    memset(flash+a-SCYLLA_APP_BASE,0xff,SECTOR);return true;
}
static bool program(uint32_t a,const uint8_t p[32]) {
    assert(a>=SCYLLA_APP_BASE && a<=SCYLLA_RECORD_ADDRESS && !(a&31));
    if(++calls==fail_at) return false;
    uint8_t *d=flash+a-SCYLLA_APP_BASE;
    for(unsigned i=0;i<32;i++){assert(d[i]==0xff);d[i]=p[i];}
    return true;
}
static const uint8_t *view(uint32_t a,size_t n) {
    assert(a>=SCYLLA_APP_BASE && a<SCYLLA_APP_END && n<=SCYLLA_APP_END-a);
    return flash+a-SCYLLA_APP_BASE;
}
int main(void) {
    uint8_t image[65]={0,0,2,0x20,9,0,2,8};
    scylla_image_manifest m={SCYLLA_MANIFEST_MAGIC,1,SCYLLA_APP_BASE,sizeof image,scylla_crc32(image,sizeof image)}, decoded;
    scylla_update_ops ops={erase,program,view};
    memset(flash,0xff,sizeof flash);
    assert(scylla_update_image(&ops,&m,image,sizeof image));
    assert(calls==10);
    assert(scylla_record_decode(&decoded,view(SCYLLA_RECORD_ADDRESS,32)));
    assert(scylla_image_verify(&decoded,flash,sizeof flash));
    for(unsigned f=2;f<=10;f++){
        calls=0;fail_at=0;assert(scylla_update_image(&ops,&m,image,sizeof image));
        calls=0;fail_at=f;assert(!scylla_update_image(&ops,&m,image,sizeof image));
        assert(!scylla_record_decode(&decoded,view(SCYLLA_RECORD_ADDRESS,32)));
    }
    calls=0;image[20]=1;
    assert(!scylla_update_image(&ops,&m,image,sizeof image));assert(calls==0);
    return 0;
}
