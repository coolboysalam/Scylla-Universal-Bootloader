#include "stream_update.h"
#include <assert.h>
#include <string.h>
static uint8_t image[1025]={0,0,2,0x20,9,0,2,8};
static uint8_t flash[SCYLLA_APP_END-SCYLLA_APP_BASE];
static unsigned reads, fail_read, erases;
static bool read_file(void *ctx,uint32_t off,uint8_t *p,size_t n){
    (void)ctx;
    assert(off<sizeof image && n<=sizeof image-off && n<=512);
    if(++reads==fail_read)return false;
    memcpy(p,image+off,n);return true;
}
static bool erase(uint32_t a){
    assert(a>=SCYLLA_APP_BASE && a<=SCYLLA_APP_END-0x20000u && !(a&0x1ffffu));
    erases++;memset(flash+a-SCYLLA_APP_BASE,255,0x20000u);return true;
}
static bool program(uint32_t a,const uint8_t p[32]){
    assert(a>=SCYLLA_APP_BASE && a<=SCYLLA_RECORD_ADDRESS && !(a&31));
    memcpy(flash+a-SCYLLA_APP_BASE,p,32);return true;
}
static const uint8_t *view(uint32_t a,size_t n){
    assert(a>=SCYLLA_APP_BASE && a<SCYLLA_APP_END && n<=SCYLLA_APP_END-a);
    return flash+a-SCYLLA_APP_BASE;
}
int main(void){
    scylla_image_reader r={0,sizeof image,read_file};
    scylla_image_manifest m={SCYLLA_MANIFEST_MAGIC,1,SCYLLA_APP_BASE,sizeof image,scylla_crc32(image,sizeof image)},check;
    scylla_update_ops o={erase,program,view};
    fail_read=2;assert(!scylla_stream_update(&o,&r,&m));assert(erases==0);
    reads=0;fail_read=0;assert(scylla_stream_update(&o,&r,&m));
    assert(scylla_record_decode(&check,view(SCYLLA_RECORD_ADDRESS,32)));
    assert(scylla_image_verify(&check,flash,sizeof flash));
    reads=0;fail_read=5;assert(!scylla_stream_update(&o,&r,&m));
    assert(!scylla_record_decode(&check,view(SCYLLA_RECORD_ADDRESS,32)));
    return 0;
}
