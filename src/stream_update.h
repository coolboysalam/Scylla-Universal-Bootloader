#ifndef SCYLLA_STREAM_UPDATE_H
#define SCYLLA_STREAM_UPDATE_H
#include "update_manager.h"
/* Reader must represent a single immutable file snapshot. Short reads,
 * removal and media errors must return false. No DMA into DTCM. */
typedef struct {
    void *context;
    uint32_t length;
    bool (*read)(void *context,uint32_t offset,uint8_t *data,size_t length);
} scylla_image_reader;
bool scylla_stream_verify(const scylla_image_reader *r,const scylla_image_manifest *m);
bool scylla_stream_update(const scylla_update_ops *ops,const scylla_image_reader *r,const scylla_image_manifest *m);
#endif
