#include "image_manifest.h"
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) |
           ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
bool scylla_image_verify(const scylla_image_manifest *m,const uint8_t *image,size_t available) {
    if (!m || !image || m->magic!=SCYLLA_MANIFEST_MAGIC ||
        m->version!=SCYLLA_MANIFEST_VERSION || m->base!=SCYLLA_APP_BASE ||
        m->length<8u || m->length>SCYLLA_APP_END-SCYLLA_APP_BASE ||
        m->length>available) return false;
    if (!scylla_vectors_valid(le32(image),le32(image+4),m->length)) return false;
    return scylla_crc32(image,m->length)==m->crc32;
}
