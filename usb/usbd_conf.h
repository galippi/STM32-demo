#ifndef _USBD_CONF_H_
#define _USBD_CONF_H_

#include "controller.h"

#include "stm32c5xx_hal_pcd.h"

#include "FaultHandler.h"
#include "gpio_app.h"

#ifndef UNUSED
#define UNUSED(X) (void)X      /* To avoid gcc/g++ warnings */
#endif

#ifndef __PACKED
#define __PACKED __attribute__((__packed__))
#endif

#define USBD_CLASS_BOS_ENABLED 0

/*---------- -----------*/
#define USBD_MAX_NUM_INTERFACES     1
/*---------- -----------*/
#define USBD_MAX_NUM_CONFIGURATION     1
/*---------- -----------*/
#define USBD_MAX_STR_DESC_SIZ     512
/*---------- -----------*/
#define USBD_DEBUG_LEVEL     0
/*---------- -----------*/
#define USBD_SELF_POWERED     1
/*---------- -----------*/
#define MAX_STATIC_ALLOC_SIZE     512

/****************************************/
/* #define for FS and HS identification */
#define DEVICE_FS 		0

/** Alias for memory allocation. */
void *USBD_static_malloc(uint32_t size);
#define USBD_malloc         (uint32_t *)USBD_static_malloc

/** Alias for memory release. */
void USBD_static_free(void *p);
#define USBD_free           USBD_static_free

static inline void Error_Handler(void)
{
  CAT_Error(CAT_USBError, 0);
}

#ifdef PIN_USB_DP_PU

#define USBD_dp_pullup_enable(p_usb) do { \
        (void)p_usb; \
        GPIO_Set(PIN_USB_DP_PU, 0); \
    }while(0)

#define USBD_dp_pullup_disable(p_usb) do { \
        p_usb->BCDR &= ~(USB_BCDR_DPPU_DPD); \
        GPIO_Set(PIN_USB_DP_PU, 1); \
    }while(0)

#define USBD_dp_pulldown_enable(p_usb) do { \
        Error_Handler(); \
    }while(0)

#endif

void USB_task_init(void);
void USB_task_1ms(void);

uint16_t usbTx(const void *dataPtr, uint16_t len);
uint16_t usbRx(void *dataPtr, uint16_t bufLen);
uint16_t usbRxCopyToQueue(const void *dataPtr, uint16_t bufLen);

void USB_LP_IRQHandler(void);

#endif /* _USBD_CONF_H_ */
