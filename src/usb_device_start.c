#include "usbd_core.h"
#include "usbd_cdc.h"
#include "usb_cdc_adapter.h"
#include "usb_descriptors.h"
#include "board_io.h"
static USBD_HandleTypeDef device;
/* Not called from startup yet. Requires implemented USBD_LL hooks,
 * valid USB clock recovery, PHY, IRQ vector and safe board startup. */
bool scylla_usb_device_start(void){
    if(!scylla_prepare_usb_clock(1000000u)) return false;
    if(USBD_Init(&device,&scylla_descriptors,0)!=USBD_OK) return false;
    if(USBD_RegisterClass(&device,USBD_CDC_CLASS)!=USBD_OK ||
       !scylla_cdc_attach(&device) || USBD_Start(&device)!=USBD_OK){
        USBD_DeInit(&device);
        return false;
    }
    return true;
}
