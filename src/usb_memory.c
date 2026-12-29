#include "usbd_cdc.h"
/* One class allocation, statically aligned. Single CDC instance only. */
static USBD_CDC_HandleTypeDef storage;
static uint8_t allocated;
void *scylla_usb_alloc(size_t n) {
    if (allocated || n>sizeof storage) return NULL;
    allocated=1;
    memset(&storage,0,sizeof storage);
    return &storage;
}
void scylla_usb_free(void *p) {
    if(p==&storage) allocated=0;
}
