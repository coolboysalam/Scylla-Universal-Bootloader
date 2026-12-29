#include <stddef.h>
#include "diskio.h"
#include "sd_block.h"
#ifdef SCYLLA_SD_STAGING
#define SD_ACCESS_STATUS 0
#else
#define SD_ACCESS_STATUS STA_PROTECT
#endif
DSTATUS disk_status(BYTE d){return d || !scylla_sd_count()?STA_NOINIT:SD_ACCESS_STATUS;}
DSTATUS disk_initialize(BYTE d){return d || !scylla_sd_open()?STA_NOINIT:SD_ACCESS_STATUS;}
DRESULT disk_read(BYTE d,BYTE *p,LBA_t sector,UINT count){
    if(d || !p || !count)return RES_PARERR;
    uint32_t total=scylla_sd_count();
    if(!total)return RES_NOTRDY;
    if(sector>=total || count>total-sector)return RES_PARERR;
    for(UINT i=0;i<count;i++)if(!scylla_sd_read((uint32_t)sector+i,p+(size_t)i*512u))return RES_ERROR;
    return RES_OK;
}
DRESULT disk_write(BYTE d,const BYTE *p,LBA_t sector,UINT count){
#ifdef SCYLLA_SD_STAGING
    if(d || !p || !count)return RES_PARERR;
    uint32_t total=scylla_sd_count();
    if(!total)return RES_NOTRDY;
    if(sector>=total || count>total-sector)return RES_PARERR;
    for(UINT i=0;i<count;i++)if(!scylla_sd_write((uint32_t)sector+i,p+(size_t)i*512u))return RES_ERROR;
    return RES_OK;
#else
    (void)d;(void)p;(void)sector;(void)count;return RES_WRPRT;
#endif
}
DRESULT disk_ioctl(BYTE d,BYTE cmd,void *p){
    if(d)return RES_PARERR;
    if(!scylla_sd_count())return RES_NOTRDY;
    if(cmd==CTRL_SYNC){
#ifdef SCYLLA_SD_STAGING
        return scylla_sd_sync()?RES_OK:RES_ERROR;
#else
        return RES_OK;
#endif
    }
    if(!p)return RES_PARERR;
    if(cmd==GET_SECTOR_COUNT){*(LBA_t *)p=scylla_sd_count();return RES_OK;}
    if(cmd==GET_SECTOR_SIZE){*(WORD *)p=512;return RES_OK;}
    if(cmd==GET_BLOCK_SIZE){*(DWORD *)p=1;return RES_OK;}
    return RES_PARERR;
}
