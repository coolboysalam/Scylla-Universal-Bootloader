#include "ff.h"
#include "stream_update.h"
#include "sd_block.h"
static FATFS fs;
static FIL file;
static bool opened;
static bool read_at(void *ctx,uint32_t offset,uint8_t *p,size_t n){
    FIL *f=ctx;UINT got=0;
    return opened && n<=512 && f_lseek(f,offset)==FR_OK &&
           f_read(f,p,(UINT)n,&got)==FR_OK && got==n;
}
/* Read-only package: FIRMWARE.BIN plus FIRMWARE.MAN, the 32-byte
 * manifest record. No automatic update on insertion or boot.
 * Caller must explicitly authorize the destructive update operation. */
bool scylla_sd_update_candidate(const scylla_update_ops *ops,bool authorized){
    if(!authorized || !ops || opened)return false;
    bool ok=false;
    uint8_t record[32];UINT got=0;
    scylla_image_manifest m;
    FIL manifest;
    if(f_mount(&fs,"0:",1)!=FR_OK)goto done;
    if(f_open(&manifest,"0:/FIRMWARE.MAN",FA_READ)!=FR_OK)goto done;
    bool valid=f_size(&manifest)==32 && f_read(&manifest,record,32,&got)==FR_OK && got==32;
    if(f_close(&manifest)!=FR_OK || !valid || !scylla_record_decode(&m,record))goto done;
    if(f_open(&file,"0:/FIRMWARE.BIN",FA_READ)!=FR_OK)goto done;
    opened=true;
    if(f_size(&file)!=m.length)goto done;
    const uint8_t *previous=ops->view?ops->view(SCYLLA_RECORD_ADDRESS,32):0;
    scylla_image_manifest old;
    if(previous && scylla_record_decode(&old,previous) && old.length==m.length && old.crc32==m.crc32 &&
       scylla_image_verify(&old,ops->view(SCYLLA_APP_BASE,old.length),old.length)){
        ok=true;goto done;
    }
    scylla_image_reader reader={&file,m.length,read_at};
    ok=scylla_stream_update(ops,&reader,&m);
done:
    if(opened){if(f_close(&file)!=FR_OK)ok=false;opened=false;}
    f_mount(0,"0:",0);scylla_sd_close();return ok;
}
