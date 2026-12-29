#ifndef SCYLLA_ESP_BRIDGE_H
#define SCYLLA_ESP_BRIDGE_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#define SCYLLA_BRIDGE_CAPACITY 512u
typedef struct {
    uint8_t bytes[SCYLLA_BRIDGE_CAPACITY];
    size_t read_pos, write_pos, used;
} scylla_bridge_queue;
bool scylla_bridge_enqueue(scylla_bridge_queue *q,const uint8_t *data,size_t len);
size_t scylla_bridge_peek(const scylla_bridge_queue *q,uint8_t *out,size_t cap);
bool scylla_bridge_consume(scylla_bridge_queue *q,size_t len);
#endif
