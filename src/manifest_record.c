#include "manifest_record.h"
static void put(uint8_t *p,uint32_t v) {
    for(unsigned i=0;i<4;i++) p[i]=(uint8_t)(v>>(8*i));
}
static uint32_t get(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static bool valid(const scylla_image_manifest *m) {
    return m && m->magic==SCYLLA_MANIFEST_MAGIC && m->version==SCYLLA_MANIFEST_VERSION &&
           m->base==SCYLLA_APP_BASE && m->length>=8u && m->length<=SCYLLA_IMAGE_MAX;
}
bool scylla_record_encode(uint8_t out[32],const scylla_image_manifest *m) {
    if(!out || !valid(m)) return false;
    put(out,m->magic); put(out+4,m->version); put(out+8,m->base);
    put(out+12,m->length); put(out+16,m->crc32);
    put(out+20,0x434f4d54u); put(out+24,0u);
    put(out+28,scylla_crc32(out,28));
    return true;
}
bool scylla_record_decode(scylla_image_manifest *m,const uint8_t in[32]) {
    if(!m || !in || get(in+20)!=0x434f4d54u || get(in+24)!=0 ||
       get(in+28)!=scylla_crc32(in,28)) return false;
    scylla_image_manifest candidate={get(in),get(in+4),get(in+8),get(in+12),get(in+16)};
    if(!valid(&candidate)) return false;
    *m=candidate; return true;
}
