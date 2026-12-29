#include "manifest_record.h"
#include <assert.h>
#include <string.h>
int main(void) {
    uint8_t r[32];
    scylla_image_manifest m={SCYLLA_MANIFEST_MAGIC,1,SCYLLA_APP_BASE,SCYLLA_IMAGE_MAX,123},decoded;
    assert(SCYLLA_RECORD_ADDRESS==0x080DFFE0u);
    memset(r,255,sizeof r);
    assert(!scylla_record_decode(&decoded,r));
    assert(scylla_record_encode(r,&m));
    assert(scylla_record_decode(&decoded,r));
    assert(decoded.length==m.length && decoded.crc32==123);
    for(unsigned i=0;i<32;i++){r[i]^=1;assert(!scylla_record_decode(&decoded,r));r[i]^=1;}
    m.length++;
    assert(!scylla_record_encode(r,&m));
    return 0;
}
