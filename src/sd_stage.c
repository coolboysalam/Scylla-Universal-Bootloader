#include "sd_stage.h"
#ifdef SCYLLA_SD_STAGING
#include "ff.h"
#include "sd_block.h"
static FATFS fs;
static FIL temp;
static bool mounted,opened,owned;
static uint32_t expected;
#define STAGE_PATH "0:/SCYLLA.TMP"
static void discard(void *ctx){
    (void)ctx;
    if(opened){f_close(&temp);opened=false;}
    if(mounted && owned)f_unlink(STAGE_PATH);
    if(mounted)f_mount(0,"0:",0);
    mounted=owned=false;expected=0;
    scylla_sd_close();
}
static bool create(void *ctx,uint32_t length){
    (void)ctx;
    if(mounted || opened || !length || length>SCYLLA_IMAGE_MAX)return false;
    /* Never overwrite a stale candidate or unrelated file. Explicit cleanup
       on the PC is required after an interrupted session. */
    if(f_mount(&fs,"0:",1)!=FR_OK){f_mount(0,"0:",0);scylla_sd_close();return false;}
    mounted=true;
    if(f_open(&temp,STAGE_PATH,FA_CREATE_NEW|FA_READ|FA_WRITE)!=FR_OK){discard(0);return false;}
    opened=owned=true;expected=length;return true;
}
static bool write_at(void *ctx,uint32_t offset,const uint8_t *p,size_t n){
    (void)ctx;UINT got=0;
    return opened && p && n && n<=512 && offset<=expected && n<=expected-offset &&
           f_size(&temp)==offset && f_lseek(&temp,offset)==FR_OK &&
           f_write(&temp,p,(UINT)n,&got)==FR_OK && got==n;
}
static bool sync_file(void *ctx){
    (void)ctx;
    return opened && f_size(&temp)==expected && f_sync(&temp)==FR_OK && scylla_sd_sync();
}
static bool read_at(void *ctx,uint32_t offset,uint8_t *p,size_t n){
    (void)ctx;UINT got=0;
    return opened && p && n<=512 && offset<=expected && n<=expected-offset &&
           f_size(&temp)==expected && f_lseek(&temp,offset)==FR_OK &&
           f_read(&temp,p,(UINT)n,&got)==FR_OK && got==n;
}
static const scylla_stage_media media={0,create,write_at,sync_file,read_at,discard};
const scylla_stage_media *scylla_sd_stage_media(void){return &media;}
#else
const scylla_stage_media *scylla_sd_stage_media(void){return 0;}
#endif
