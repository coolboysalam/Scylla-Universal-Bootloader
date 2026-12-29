#ifndef SCYLLA_UPDATE_MANAGER_H
#define SCYLLA_UPDATE_MANAGER_H
#include "manifest_record.h"
typedef struct {
    bool (*erase)(uint32_t address);
    bool (*program)(uint32_t address,const uint8_t data[32]);
    const uint8_t *(*view)(uint32_t address,size_t length);
} scylla_update_ops;
/* Caller must stage the entire immutable candidate outside internal flash,
 * validate board recovery conditions and disconnect actuator power.
 * The view callback must provide coherent reads and handle flash ECC errors. */
bool scylla_update_image(const scylla_update_ops *ops,const scylla_image_manifest *m,const uint8_t *image,size_t available);
#endif
