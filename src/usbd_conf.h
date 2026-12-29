#ifndef SCYLLA_USBD_CONF_H
#define SCYLLA_USBD_CONF_H
#include "stm32h7xx_hal.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define USBD_MAX_NUM_INTERFACES 2U
#define USBD_MAX_NUM_CONFIGURATION 1U
#define USBD_MAX_STR_DESC_SIZ 128U
#define USBD_SELF_POWERED 1U
#define USBD_DEBUG_LEVEL 0U
#define USBD_LPM_ENABLED 0U
#define USBD_SUPPORT_USER_STRING_DESC 0U
#define USBD_CLASS_USER_STRING_DESC 0U
void *scylla_usb_alloc(size_t n);
void scylla_usb_free(void *p);
#define USBD_malloc scylla_usb_alloc
#define USBD_free scylla_usb_free
#ifndef UNUSED
#define UNUSED(x) ((void)(x))
#endif
#define USBD_memset memset
#define USBD_memcpy memcpy
#endif
