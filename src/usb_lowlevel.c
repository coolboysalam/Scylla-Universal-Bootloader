#include "stm32h7xx_hal.h"
#include "usbd_core.h"
#include "usbd_cdc.h"

/* Compile-only adapter. Board power, clock recovery, vector table and
 * HAL timebase must be validated before calling from startup. */
static PCD_HandleTypeDef pcd;
static USBD_StatusTypeDef status(HAL_StatusTypeDef x) {
    return x==HAL_OK?USBD_OK:x==HAL_BUSY?USBD_BUSY:USBD_FAIL;
}
static USBD_HandleTypeDef *device(PCD_HandleTypeDef *h) {
    return (USBD_HandleTypeDef *)h->pData;
}
void HAL_PCD_SetupStageCallback(PCD_HandleTypeDef *h) {
    USBD_LL_SetupStage(device(h),(uint8_t *)h->Setup);
}
void HAL_PCD_DataOutStageCallback(PCD_HandleTypeDef *h,uint8_t ep) {
    USBD_LL_DataOutStage(device(h),ep,h->OUT_ep[ep].xfer_buff);
}
void HAL_PCD_DataInStageCallback(PCD_HandleTypeDef *h,uint8_t ep) {
    USBD_LL_DataInStage(device(h),ep,h->IN_ep[ep].xfer_buff);
}
void HAL_PCD_ResetCallback(PCD_HandleTypeDef *h) {
    USBD_LL_SetSpeed(device(h),USBD_SPEED_FULL);
    USBD_LL_Reset(device(h));
}
void HAL_PCD_SuspendCallback(PCD_HandleTypeDef *h) { USBD_LL_Suspend(device(h)); }
void HAL_PCD_ResumeCallback(PCD_HandleTypeDef *h) { USBD_LL_Resume(device(h)); }
void HAL_PCD_SOFCallback(PCD_HandleTypeDef *h) { USBD_LL_SOF(device(h)); }
void HAL_PCD_ConnectCallback(PCD_HandleTypeDef *h) { USBD_LL_DevConnected(device(h)); }
void HAL_PCD_DisconnectCallback(PCD_HandleTypeDef *h) { USBD_LL_DevDisconnected(device(h)); }
void OTG_HS_IRQHandler(void) { HAL_PCD_IRQHandler(&pcd); }

/* Caller must configure PA11/PA12, USB supply, kernel clock and NVIC.
 * Do not enable the IRQ until the real vector table is installed. */
USBD_StatusTypeDef USBD_LL_Init(USBD_HandleTypeDef *d) {
    pcd.Instance=USB_OTG_HS;
    pcd.Init.dev_endpoints=6;
    pcd.Init.speed=PCD_SPEED_FULL;
    pcd.Init.phy_itface=PCD_PHY_EMBEDDED;
    pcd.Init.ep0_mps=0; /* encoded 64-byte EP0 size */
    pcd.Init.dma_enable=0;
    pcd.Init.vbus_sensing_enable=0;
    pcd.pData=d;
    d->pData=&pcd;
    if(HAL_PCD_Init(&pcd)!=HAL_OK) return USBD_FAIL;
    if(HAL_PCDEx_SetRxFiFo(&pcd,128)!=HAL_OK ||
       HAL_PCDEx_SetTxFiFo(&pcd,0,64)!=HAL_OK ||
       HAL_PCDEx_SetTxFiFo(&pcd,1,128)!=HAL_OK ||
       HAL_PCDEx_SetTxFiFo(&pcd,2,32)!=HAL_OK) {
        HAL_PCD_DeInit(&pcd);
        return USBD_FAIL;
    }
    return USBD_OK;
}
USBD_StatusTypeDef USBD_LL_DeInit(USBD_HandleTypeDef *d) { return status(HAL_PCD_DeInit(d->pData)); }
USBD_StatusTypeDef USBD_LL_Start(USBD_HandleTypeDef *d) { return status(HAL_PCD_Start(d->pData)); }
USBD_StatusTypeDef USBD_LL_Stop(USBD_HandleTypeDef *d) { return status(HAL_PCD_Stop(d->pData)); }
USBD_StatusTypeDef USBD_LL_OpenEP(USBD_HandleTypeDef *d,uint8_t a,uint8_t t,uint16_t m) { return status(HAL_PCD_EP_Open(d->pData,a,m,t)); }
USBD_StatusTypeDef USBD_LL_CloseEP(USBD_HandleTypeDef *d,uint8_t a) { return status(HAL_PCD_EP_Close(d->pData,a)); }
USBD_StatusTypeDef USBD_LL_FlushEP(USBD_HandleTypeDef *d,uint8_t a) { return status(HAL_PCD_EP_Flush(d->pData,a)); }
USBD_StatusTypeDef USBD_LL_StallEP(USBD_HandleTypeDef *d,uint8_t a) { return status(HAL_PCD_EP_SetStall(d->pData,a)); }
USBD_StatusTypeDef USBD_LL_ClearStallEP(USBD_HandleTypeDef *d,uint8_t a) { return status(HAL_PCD_EP_ClrStall(d->pData,a)); }
uint8_t USBD_LL_IsStallEP(USBD_HandleTypeDef *d,uint8_t a) {
    PCD_HandleTypeDef *h=d->pData;
    return (a&0x80)?h->IN_ep[a&0x7f].is_stall:h->OUT_ep[a&0x7f].is_stall;
}
USBD_StatusTypeDef USBD_LL_SetUSBAddress(USBD_HandleTypeDef *d,uint8_t a) { return status(HAL_PCD_SetAddress(d->pData,a)); }
USBD_StatusTypeDef USBD_LL_Transmit(USBD_HandleTypeDef *d,uint8_t a,uint8_t *p,uint32_t n) { return status(HAL_PCD_EP_Transmit(d->pData,a,p,n)); }
USBD_StatusTypeDef USBD_LL_PrepareReceive(USBD_HandleTypeDef *d,uint8_t a,uint8_t *p,uint32_t n) { return status(HAL_PCD_EP_Receive(d->pData,a,p,n)); }
uint32_t USBD_LL_GetRxDataSize(USBD_HandleTypeDef *d,uint8_t a) { return HAL_PCD_EP_GetRxCount(d->pData,a); }
void USBD_LL_Delay(uint32_t n) { HAL_Delay(n); }
