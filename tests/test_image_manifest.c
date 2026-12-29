#include "image_manifest.h"
#include <assert.h>
int main(void) {
    uint8_t image[32]={0,0,2,0x20,0x09,0,2,8};
    scylla_image_manifest m={SCYLLA_MANIFEST_MAGIC,1,SCYLLA_APP_BASE,sizeof image,scylla_crc32(image,sizeof image)};
    assert(scylla_image_verify(&m,image,sizeof image));
    assert(!scylla_image_verify(&m,image,31));
    image[12]=1;
    assert(!scylla_image_verify(&m,image,sizeof image));
    image[12]=0;
    m.base=0x08000000;
    assert(!scylla_image_verify(&m,image,sizeof image));
    m.base=SCYLLA_APP_BASE;
    m.length=0xffffffff;
    assert(!scylla_image_verify(&m,image,sizeof image));
    return 0;
}
