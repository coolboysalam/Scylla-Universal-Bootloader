#ifndef SCYLLA_SD_STAGE_H
#define SCYLLA_SD_STAGE_H
#include "stage_store.h"
/* Dedicated recovery card only. Serialized foreground caller must own volume 0.
 * No auto-install after reset: temporary file is not an authorization marker. */
const scylla_stage_media *scylla_sd_stage_media(void);
#endif
