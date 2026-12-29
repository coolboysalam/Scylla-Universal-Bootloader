#include "update_manager.h"
#include <string.h>
#define SECTOR 0x20000u
#define LAST_SECTOR (SCYLLA_APP_END-SECTOR)
bool scylla_update_image(const scylla_update_ops *ops,const scylla_image_manifest *m,const uint8_t *image,size_t available) {
    uint8_t record[32],word[32];
    if(!ops || !ops->erase || !ops->program || !ops->view ||
       !scylla_record_encode(record,m) || !scylla_image_verify(m,image,available)) return false;
    /* Invalidate the old record before any other application sector changes.
     * An interrupted update requires recovery, not rollback to the old image. */
    if(!ops->erase(LAST_SECTOR)) return false;
    for(uint32_t a=SCYLLA_APP_BASE;a<LAST_SECTOR;a+=SECTOR)
        if(!ops->erase(a)) return false;
    for(uint32_t offset=0;offset<m->length;offset+=32u) {
        size_t n=m->length-offset;
        if(n>32u) n=32u;
        memset(word,0xff,sizeof word);
        memcpy(word,image+offset,n);
        if(!ops->program(SCYLLA_APP_BASE+offset,word)) return false;
    }
    const uint8_t *written=ops->view(SCYLLA_APP_BASE,m->length);
    if(!scylla_image_verify(m,written,m->length)) return false;
    if(!ops->program(SCYLLA_RECORD_ADDRESS,record)) return false;
    const uint8_t *readback=ops->view(SCYLLA_RECORD_ADDRESS,32);
    scylla_image_manifest verified;
    return readback && !memcmp(readback,record,32) && scylla_record_decode(&verified,readback);
}
