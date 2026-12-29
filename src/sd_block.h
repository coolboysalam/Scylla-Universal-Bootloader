#ifndef SCYLLA_SD_BLOCK_H
#define SCYLLA_SD_BLOCK_H
#include <stdint.h>
#include <stdbool.h>
bool scylla_sd_open(void);
bool scylla_sd_read(uint32_t lba,uint8_t out[512]);
uint32_t scylla_sd_count(void);
void scylla_sd_close(void);
#ifdef SCYLLA_SD_STAGING
bool scylla_sd_write(uint32_t lba,const uint8_t in[512]);
bool scylla_sd_sync(void);
#endif
#endif
