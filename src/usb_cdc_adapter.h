#ifndef SCYLLA_USB_CDC_ADAPTER_H
#define SCYLLA_USB_CDC_ADAPTER_H
#include "usbd_cdc.h"
#include <stdbool.h>
bool scylla_cdc_attach(USBD_HandleTypeDef *device);
void scylla_cdc_service(void);
void scylla_cdc_authorize_bridge(bool authorized);
#ifdef SCYLLA_SD_STAGING
#include "update_manager.h"
/* Board policy only, before USB attach. Callback must check physical
 * recovery authorization and validated electrical/flash conditions. */
bool scylla_cdc_configure_install(const scylla_update_ops *,bool (*authorize)(void));
#endif
#endif
