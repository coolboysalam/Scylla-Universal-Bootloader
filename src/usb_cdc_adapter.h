#ifndef SCYLLA_USB_CDC_ADAPTER_H
#define SCYLLA_USB_CDC_ADAPTER_H
#include "usbd_cdc.h"
#include <stdbool.h>
bool scylla_cdc_attach(USBD_HandleTypeDef *device);
void scylla_cdc_service(void);
void scylla_cdc_authorize_bridge(bool authorized);
#endif
