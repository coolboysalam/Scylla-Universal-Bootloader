#ifndef SCYLLA_MANIFEST_RECORD_H
#define SCYLLA_MANIFEST_RECORD_H
#include "image_manifest.h"
#define SCYLLA_RECORD_BYTES 32u
#define SCYLLA_RECORD_ADDRESS (SCYLLA_APP_END-SCYLLA_RECORD_BYTES)
#define SCYLLA_IMAGE_MAX (SCYLLA_RECORD_ADDRESS-SCYLLA_APP_BASE)
bool scylla_record_encode(uint8_t out[32],const scylla_image_manifest *m);
bool scylla_record_decode(scylla_image_manifest *m,const uint8_t in[32]);
#endif
