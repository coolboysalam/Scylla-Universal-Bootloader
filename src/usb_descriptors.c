#include "usb_descriptors.h"
/* Private lab build only. A legitimately allocated VID/PID must be supplied
 * by the integrator before linking a distributable device. */
#ifndef SCYLLA_USB_VID
#error Supply an authorized SCYLLA_USB_VID
#endif
#ifndef SCYLLA_USB_PID
#error Supply an authorized SCYLLA_USB_PID
#endif
static uint8_t device[18] __attribute__((aligned(4)))={
    18,1,0x00,0x02,0x02,0x00,0x00,64,
    SCYLLA_USB_VID&255,(SCYLLA_USB_VID>>8)&255,
    SCYLLA_USB_PID&255,(SCYLLA_USB_PID>>8)&255,
    0x01,0x00,1,2,0,1
};
static uint8_t lang[4] __attribute__((aligned(4)))={4,3,9,4};
static uint8_t str[128] __attribute__((aligned(4)));
static uint8_t *string(const char *s,uint16_t *n){
    unsigned k=0;
    while(s[k] && k<63){str[2+k*2]=(uint8_t)s[k];str[3+k*2]=0;k++;}
    str[0]=(uint8_t)(2+2*k);str[1]=3;*n=str[0];return str;
}
static uint8_t *get_device(USBD_SpeedTypeDef speed,uint16_t *n){(void)speed;*n=sizeof device;return device;}
static uint8_t *get_lang(USBD_SpeedTypeDef speed,uint16_t *n){(void)speed;*n=sizeof lang;return lang;}
static uint8_t *get_mfr(USBD_SpeedTypeDef speed,uint16_t *n){(void)speed;return string("Scylla community project",n);}
static uint8_t *get_product(USBD_SpeedTypeDef speed,uint16_t *n){(void)speed;return string("Scylla Recovery Prototype",n);}
static uint8_t *get_serial(USBD_SpeedTypeDef speed,uint16_t *n){(void)speed;return string("",n);}
static uint8_t *get_config(USBD_SpeedTypeDef speed,uint16_t *n){(void)speed;return string("Recovery CDC",n);}
static uint8_t *get_interface(USBD_SpeedTypeDef speed,uint16_t *n){(void)speed;return string("Serial Bridge",n);}
USBD_DescriptorsTypeDef scylla_descriptors={
    .GetDeviceDescriptor=get_device,.GetLangIDStrDescriptor=get_lang,
    .GetManufacturerStrDescriptor=get_mfr,.GetProductStrDescriptor=get_product,
    .GetSerialStrDescriptor=get_serial,.GetConfigurationStrDescriptor=get_config,
    .GetInterfaceStrDescriptor=get_interface
};
