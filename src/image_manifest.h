#ifndef SCYLLA_IMAGE_MANIFEST_H
#define SCYLLA_IMAGE_MANIFEST_H
#include "boot_manager.h"
#define SCYLLA_MANIFEST_MAGIC 0x53435931u
#define SCYLLA_MANIFEST_VERSION 1u
/* Manifest storage/commit mechanism not yet assigned.
 * CRC detects accidental corruption, not malicious modification. */
typedef struct {
    uint32_t magic, version, base, length, crc32;
} scylla_image_manifest;
bool scylla_image_verify(const scylla_image_manifest *m,const uint8_t *image,size_t available);
#endif
