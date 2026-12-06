#include "controller.h"

#include "stm32c5xx_hal_pcd.h"
#include "mx_usb_drd_fs.h"
#include "usbd_core.h"
#include "usbd_cdc.h"
#include "usbd_cdc_if.h"
#include "usbd_desc.h"

#include "timer_app.h"
#include "util.h"

#include "usbd_conf.h"

#include "FaultHandler.h"
#include "atomic.h"

/* USB Device Core handle declaration. */
USBD_HandleTypeDef hUsbDeviceFS;

hal_pcd_handle_t *hpcd_USB_FS = NULL;

#include "queue.h"

QUEUE_CREATE(usbTxQueue, 127);
QUEUE_CREATE(usbRxQueue, CDC_DATA_HS_MAX_PACKET_SIZE);

static void usb_detError(const char *caller, ...)
{
    CAT_Error(CAT_USBError, (uint32_t)caller);
}

/**
  * @brief  Static single allocation.
  * @param  size: Size of allocated memory
  * @retval None
  */
void *USBD_static_malloc(uint32_t size)
{
  UNUSED(size);
  static uint32_t mem[(sizeof(USBD_CDC_HandleTypeDef)/4)+1];/* On 32-bit boundary */
  return mem;
}

/**
  * @brief  Dummy memory free
  * @param  p: Pointer to allocated  memory address
  * @retval None
  */
void USBD_static_free(void *p)
{
  UNUSED(p);
}

/**
  * @brief  Retuns the USB status depending on the HAL status:
  * @param  hal_status: HAL status
  * @retval USB status
  */
static USBD_StatusTypeDef USBD_Get_USB_Status(hal_status_t hal_status)
{
  USBD_StatusTypeDef usb_status = USBD_OK;

  switch (hal_status)
  {
    case HAL_OK :
      usb_status = USBD_OK;
    break;
    case HAL_ERROR :
      usb_status = USBD_FAIL;
    break;
    case HAL_BUSY :
      usb_status = USBD_BUSY;
    break;
    case HAL_TIMEOUT :
      usb_status = USBD_FAIL;
    break;
    default :
      usb_status = USBD_FAIL;
    break;
  }
  return usb_status;
}

//static uint32_t _USB_ReadInterrupts(void)
//{
//  return USB_ReadInterrupts(hpcd_USB_FS.Instance) & hpcd_USB_FS.Instance->CNTR;
//}

//extern void USB_LP_IRQErrorCb(hal_pcd_handle_t *hpcd);
//void USB_LP_IRQErrorCb(hal_pcd_handle_t *hpcd)
//{
//    hpcd->Instance->CNTR &= ~USB_ISTR_ERR; // disable error IT
//}

/**
  * Init USB device Library, add supported class and start the library
  * @retval None
  */
static void MX_USB_DEVICE_Init(void)
{
  /* USER CODE BEGIN USB_DEVICE_Init_PreTreatment */

  /* USER CODE END USB_DEVICE_Init_PreTreatment */

  /* Init Device Library, add supported class and start the library. */
  if (USBD_Init(&hUsbDeviceFS, const_cast_(USBD_DescriptorsTypeDef*)&FS_Desc, DEVICE_FS) != USBD_OK)
  {
    Error_Handler();
  }
  if (USBD_RegisterClass(&hUsbDeviceFS, const_cast_(USBD_ClassTypeDef*)&USBD_CDC) != USBD_OK)
  {
    Error_Handler();
  }
  if (USBD_CDC_RegisterInterface(&hUsbDeviceFS, &USBD_Interface_fops_FS) != USBD_OK)
  {
    Error_Handler();
  }
  if (USBD_Start(&hUsbDeviceFS) != USBD_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN USB_DEVICE_Init_PostTreatment */

  /* USER CODE END USB_DEVICE_Init_PostTreatment */
}

void USB_task_init(void)
{
    // These shall be before any other USB functions
    if ((queueInit(&usbTxQueue) != 0) ||
        (queueInit(&usbRxQueue) != 0))
        Error_Handler();

    MX_USB_DEVICE_Init();
}

static void usbTxPoll(void)
{
    static uint8_t usbTxQueueLock;
    if (atomicLock(&usbTxQueueLock) != 0)
        return; // queue processing is in progress
    static tQueueIdx txNum;
    if (txNum != 0) {
        queueRemoveOutData(&usbTxQueue, txNum);
        txNum = 0;
    }
    if (!queueIsEmpty(&usbTxQueue)) {
        txNum = 64; // max chunk of data
        const void *ptr = queueGetOutBuffer(&usbTxQueue, &txNum);
        if (txNum != 0)
            if (CDC_Transmit_FS(ptr, txNum) != USBD_OK) {
                txNum = 0;
            }
    }
    atomicLockRelease(&usbTxQueueLock);
}

void USB_task_1ms(void)
{
    uwTick++;
    usbTxPoll();
}

uint16_t usbTx(const void *dataPtr, uint16_t len)
{
    queueWrite(&usbTxQueue, dataPtr, len);
    usbTxPoll();
    return len;
}

uint16_t usbRxCopyToQueue(const void *dataPtr, uint16_t len)
{
    return queueWrite(&usbRxQueue, dataPtr, len);
}

uint16_t usbRx(void *dataPtr, uint16_t bufLen)
{
    return queueRead(&usbRxQueue, dataPtr, bufLen);
}

uint32_t usbItCtr;
#define DBG_USB_COUNT 64
typedef struct {
    uint32_t t;
    uint32_t istr;
    uint32_t chep0;
    uint32_t chep0After;
}t_dbg_usb;
t_dbg_usb dbg_usb[DBG_USB_COUNT];

/**
  * @brief This function handles USB low priority interrupts.
  */
void USB_LP_IRQHandler(void)
{
  /* USER CODE BEGIN USB_LP_CAN1_RX0_IRQn 0 */
  if (usbItCtr < DBG_USB_COUNT) {
      dbg_usb[usbItCtr].t = getTimer_us();
      dbg_usb[usbItCtr].istr = USB_DRD_FS->ISTR;
      dbg_usb[usbItCtr].chep0 = USB_DRD_FS->CHEP0R;
  }
#if 0
  uint32_t itState;
  while((itState = _USB_ReadInterrupts()) != 0) { // Todo: eliminate while
      HAL_PCD_IRQHandler(&hpcd_USB_FS);
  }
#else
  HAL_PCD_IRQHandler(hpcd_USB_FS);
#endif
  if (usbItCtr < DBG_USB_COUNT)
      dbg_usb[usbItCtr].chep0After = USB_DRD_FS->CHEP0R;
  usbItCtr++;
  /* USER CODE END USB_LP_CAN1_RX0_IRQn 0 */
  //HAL_PCD_IRQHandler(&hpcd_USB_FS);
  /* USER CODE BEGIN USB_LP_CAN1_RX0_IRQn 1 */

  /* USER CODE END USB_LP_CAN1_RX0_IRQn 1 */
}

/**
  * @brief  USB Reset callback.
  * @param  hpcd PCD handle
  */
void HAL_PCD_ResetCallback(hal_pcd_handle_t *hpcd)
{
  STM32_UNUSED(hpcd);

  USBD_LL_Reset(&hUsbDeviceFS);
}

/**
  * @brief  Suspend callback.
  * When Low power mode is enabled the debug cannot be used (IAR, Keil doesn't support it)
  * @param  hpcd: PCD handle
  * @retval None
  */
void HAL_PCD_SuspendCallback(hal_pcd_handle_t *hpcd)
{
    STM32_UNUSED(hpcd);
    /* Inform USB library that core enters in suspend Mode. */
    USBD_LL_Suspend(&hUsbDeviceFS);
    /* Enter in STOP mode. */
    /* USER CODE BEGIN 2 */
#if 0
  if (hpcd->Init.low_power_enable)
  {
    /* Set SLEEPDEEP bit and SleepOnExit of Cortex System Control Register. */
    SCB->SCR |= (uint32_t)((uint32_t)(SCB_SCR_SLEEPDEEP_Msk | SCB_SCR_SLEEPONEXIT_Msk));
  }
#endif
  /* USER CODE END 2 */
}

/**
  * @brief  Resume event callback.
  * @param  hpcd PCD handle
  */
void HAL_PCD_ResumeCallback(hal_pcd_handle_t *hpcd)
{
    STM32_UNUSED(hpcd);
    USBD_LL_Resume(&hUsbDeviceFS);
}

/**
  * @brief  ISOOUTIncomplete callback.
  * @param  hpcd: PCD handle
  * @param  epnum: Endpoint number
  * @retval None
  */
void HAL_PCD_ISOOUTIncompleteCallback(hal_pcd_handle_t *hpcd, uint8_t epnum)
{
    STM32_UNUSED(hpcd);
    USBD_LL_IsoOUTIncomplete(&hUsbDeviceFS, epnum);
}

/**
  * @brief  ISOINIncomplete callback.
  * @param  hpcd: PCD handle
  * @param  epnum: Endpoint number
  * @retval None
  */
void HAL_PCD_ISOINIncompleteCallback(hal_pcd_handle_t *hpcd, uint8_t epnum)
{
    STM32_UNUSED(hpcd);
    USBD_LL_IsoINIncomplete(&hUsbDeviceFS, epnum);
}

/**
  * @brief  Connect callback.
  * @param  hpcd: PCD handle
  * @retval None
  */
void HAL_PCD_ConnectCallback(hal_pcd_handle_t *hpcd)
{
    STM32_UNUSED(hpcd);
    USBD_LL_DevConnected(&hUsbDeviceFS);
}

/**
  * @brief  Disconnect callback.
  * @param  hpcd: PCD handle
  * @retval None
  */
void HAL_PCD_DisconnectCallback(hal_pcd_handle_t *hpcd)
{
    STM32_UNUSED(hpcd);
    USBD_LL_DevDisconnected(&hUsbDeviceFS);
}

/**
  * @brief  USB Start Of Frame callback.
  * @param  hpcd PCD handle
  */
void HAL_PCD_SofCallback(hal_pcd_handle_t *hpcd)
{
    STM32_UNUSED(hpcd);
    USBD_LL_SOF(&hUsbDeviceFS);
}

/**
  * @brief  Data OUT stage callback.
  * @param  hpcd PCD handle
  * @param  ep_num endpoint number
  */
void HAL_PCD_DataOutStageCallback(hal_pcd_handle_t *hpcd, uint8_t ep_num)
{
  /* Prevent unused argument(s) compilation warning */
  STM32_UNUSED(hpcd);

  USBD_LL_DataOutStage(&hUsbDeviceFS, ep_num, (uint8_t *)hpcd->setup);
}

/**
  * @brief  Data IN stage callback.
  * @param  hpcd PCD handle
  * @param  ep_num endpoint number
  */
void HAL_PCD_DataInStageCallback(hal_pcd_handle_t *hpcd, uint8_t ep_num)
{
  USBD_LL_DataInStage(&hUsbDeviceFS, ep_num, hpcd->in_ep[ep_num].p_xfer_buffer);
}

/**
  * @brief  Setup stage callback.
  * @param  hpcd PCD handle
  */
void HAL_PCD_SetupStageCallback(hal_pcd_handle_t *hpcd)
{
  USBD_LL_SetupStage(&hUsbDeviceFS, (uint8_t*)&hpcd->setup);
}

/**
  * @brief This function provides minimum delay (in milliseconds) based
  *        on variable incremented.
  * @note In the default implementation , SysTick timer is the source of time base.
  *       It is used to generate interrupts at regular time intervals where uwTick
  *       is incremented.
  * @note This function is declared as __weak to be overwritten in case of other
  *       implementations in user file.
  * @param Delay  specifies the delay time length, in milliseconds.
  * @retval None
  */
__weak void HAL_Delay(uint32_t Delay)
{
  uint32_t tickstart = HAL_GetTick();
  uint32_t wait = Delay;

  /* Add a freq to guarantee minimum wait */
  if (wait < HAL_MAX_DELAY)
  {
    wait += (uint32_t)(uwTickFreq);
  }

  while ((HAL_GetTick() - tickstart) < wait)
  {
  }
}

/**
  * @brief Provides a tick value in millisecond.
  * @note This function is declared as __weak to be overwritten in case of other
  *       implementations in user file.
  * @retval tick value
  */
__weak uint32_t HAL_GetTick(void)
{
  return uwTick;
}

/**
  * @brief  Initializes the low level portion of the device driver.
  * @param  pdev: Device handle
  * @retval USBD status
  */
USBD_StatusTypeDef USBD_LL_Init(USBD_HandleTypeDef *pdev)
{
    (void)pdev;
#if 0
  /* Init USB Ip. */
  /* Link the driver to the stack. */
  hpcd_USB_FS.pData = pdev;
  hpcd_USB_FS = &hpcd_USB_FS;

  hpcd_USB_FS.Instance = USB_DRD_FS;
  hpcd_USB_FS.Init.dev_endpoints = 8;
  hpcd_USB_FS.Init.speed = PCD_SPEED_FULL;
  hpcd_USB_FS.Init.low_power_enable = DISABLE;
  hpcd_USB_FS.Init.lpm_enable = DISABLE;
  hpcd_USB_FS.Init.battery_charging_enable = DISABLE;
  if (HAL_PCD_Init(&hpcd_USB_FS) != HAL_OK)
  {
    Error_Handler( );
  }

#if (USE_HAL_PCD_REGISTER_CALLBACKS == 1U)
  /* Register USB PCD CallBacks */
  HAL_PCD_RegisterCallback(&hpcd_USB_FS, HAL_PCD_SOF_CB_ID, PCD_SOFCallback);
  HAL_PCD_RegisterCallback(&hpcd_USB_FS, HAL_PCD_SETUPSTAGE_CB_ID, PCD_SetupStageCallback);
  HAL_PCD_RegisterCallback(&hpcd_USB_FS, HAL_PCD_RESET_CB_ID, PCD_ResetCallback);
  HAL_PCD_RegisterCallback(&hpcd_USB_FS, HAL_PCD_SUSPEND_CB_ID, PCD_SuspendCallback);
  HAL_PCD_RegisterCallback(&hpcd_USB_FS, HAL_PCD_RESUME_CB_ID, PCD_ResumeCallback);
  HAL_PCD_RegisterCallback(&hpcd_USB_FS, HAL_PCD_CONNECT_CB_ID, PCD_ConnectCallback);
  HAL_PCD_RegisterCallback(&hpcd_USB_FS, HAL_PCD_DISCONNECT_CB_ID, PCD_DisconnectCallback);

  HAL_PCD_RegisterDataOutStageCallback(&hpcd_USB_FS, PCD_DataOutStageCallback);
  HAL_PCD_RegisterDataInStageCallback(&hpcd_USB_FS, PCD_DataInStageCallback);
  HAL_PCD_RegisterIsoOutIncpltCallback(&hpcd_USB_FS, PCD_ISOOUTIncompleteCallback);
  HAL_PCD_RegisterIsoInIncpltCallback(&hpcd_USB_FS, PCD_ISOINIncompleteCallback);
#endif /* USE_HAL_PCD_REGISTER_CALLBACKS */
  /* USER CODE BEGIN EndPoint_Configuration */
  HAL_PCDEx_PMAConfig((PCD_HandleTypeDef*)hpcd_USB_FS , 0x00 , PCD_SNG_BUF, 0x18);
  HAL_PCDEx_PMAConfig((PCD_HandleTypeDef*)hpcd_USB_FS , 0x80 , PCD_SNG_BUF, 0x58);
  /* USER CODE END EndPoint_Configuration */
  /* USER CODE BEGIN EndPoint_Configuration_CDC */
  HAL_PCDEx_PMAConfig((PCD_HandleTypeDef*)hpcd_USB_FS , 0x81 , PCD_SNG_BUF, 0xC0);
  HAL_PCDEx_PMAConfig((PCD_HandleTypeDef*)hpcd_USB_FS , 0x01 , PCD_SNG_BUF, 0x110);
  HAL_PCDEx_PMAConfig((PCD_HandleTypeDef*)hpcd_USB_FS , 0x82 , PCD_SNG_BUF, 0x100);
  /* USER CODE END EndPoint_Configuration_CDC */
#else
  hpcd_USB_FS = mx_usb_drd_fs_device_init();
  //hpcd_USB_FS->pData = pdev;
  pdev->pData = hpcd_USB_FS;
  //hpcd_USB_FS->pData = pdev;
#endif
  return USBD_OK;
}

/**
  * @brief  De-Initializes the low level portion of the device driver.
  * @param  pdev: Device handle
  * @retval USBD status
  */
USBD_StatusTypeDef USBD_LL_DeInit(USBD_HandleTypeDef *pdev)
{
  hal_status_t hal_status = HAL_OK;
  USBD_StatusTypeDef usb_status = USBD_OK;
  UNUSED(pdev);

  HAL_PCD_DeInit(hpcd_USB_FS);

  usb_status =  USBD_Get_USB_Status(hal_status);

  return usb_status;
}

/**
  * @brief  Starts the low level portion of the device driver.
  * @param  pdev: Device handle
  * @retval USBD status
  */
USBD_StatusTypeDef USBD_LL_Start(USBD_HandleTypeDef *pdev)
{
  hal_status_t hal_status;
  USBD_StatusTypeDef usb_status;
  UNUSED(pdev);

  hal_status = HAL_PCD_Start(hpcd_USB_FS);

  usb_status =  USBD_Get_USB_Status(hal_status);

  return usb_status;
}

/**
  * @brief  Stops the low level portion of the device driver.
  * @param  pdev: Device handle
  * @retval USBD status
  */
USBD_StatusTypeDef USBD_LL_Stop(USBD_HandleTypeDef *pdev)
{
  hal_status_t hal_status;
  USBD_StatusTypeDef usb_status;
  UNUSED(pdev);

  hal_status = HAL_PCD_Stop(hpcd_USB_FS);

  usb_status =  USBD_Get_USB_Status(hal_status);

  return usb_status;
}

/**
  * @brief  Sets a Stall condition on an endpoint of the Low Level Driver.
  * @param  pdev: Device handle
  * @param  ep_addr: Endpoint number
  * @retval USBD status
  */
USBD_StatusTypeDef USBD_LL_StallEP(USBD_HandleTypeDef *pdev, uint8_t ep_addr)
{
  hal_status_t hal_status;
  USBD_StatusTypeDef usb_status;

  hal_status =  HAL_PCD_SetEndpointStall(hpcd_USB_FS, ep_addr);

  if((ep_addr & 0x80) == 0x80)
  {
    pdev->ep_in[ep_addr & 0x7F].is_stall = 1;
  }
  else
  {
    pdev->ep_out[ep_addr & 0x7F].is_stall = 1;
  }

  usb_status =  USBD_Get_USB_Status(hal_status);

  return usb_status;
}

/**
  * @brief  Clears a Stall condition on an endpoint of the Low Level Driver.
  * @param  pdev: Device handle
  * @param  ep_addr: Endpoint number
  * @retval USBD status
  */
USBD_StatusTypeDef USBD_LL_ClearStallEP(USBD_HandleTypeDef *pdev, uint8_t ep_addr)
{
  hal_status_t hal_status;
  USBD_StatusTypeDef usb_status;

  hal_status =  HAL_PCD_ClearEndpointStall(hpcd_USB_FS, ep_addr);

  if((ep_addr & 0x80) == 0x80)
  {
    pdev->ep_in[ep_addr & 0x7F].is_stall = 0;
  }
  else
  {
    pdev->ep_out[ep_addr & 0x7F].is_stall = 0;
  }

  usb_status =  USBD_Get_USB_Status(hal_status);

  return usb_status;
}

/**
  * @brief  Returns Stall condition.
  * @param  pdev: Device handle
  * @param  ep_addr: Endpoint number
  * @retval Stall (1: Yes, 0: No)
  */
uint8_t USBD_LL_IsStallEP(USBD_HandleTypeDef *pdev, uint8_t ep_addr)
{
  if((ep_addr & 0x80) == 0x80)
  {
    return pdev->ep_in[ep_addr & 0x7F].is_stall;
  }
  else
  {
    return pdev->ep_out[ep_addr & 0x7F].is_stall;
  }
}


/**
  * @brief  Assigns a USB address to the device.
  * @param  pdev: Device handle
  * @param  dev_addr: Device address
  * @retval USBD status
  */
USBD_StatusTypeDef USBD_LL_SetUSBAddress(USBD_HandleTypeDef *pdev, uint8_t dev_addr)
{
  hal_status_t hal_status;
  USBD_StatusTypeDef usb_status;
  UNUSED(pdev);

  hal_status =  HAL_PCD_SetDeviceAddress(hpcd_USB_FS, dev_addr);

  usb_status =  USBD_Get_USB_Status(hal_status);

  return usb_status;
}

/**
  * @brief  Prepares an endpoint for reception.
  * @param  pdev: Device handle
  * @param  ep_addr: Endpoint number
  * @param  pbuf: Pointer to data to be received
  * @param  size: Data size
  * @retval USBD status
  */
USBD_StatusTypeDef USBD_LL_PrepareReceive(USBD_HandleTypeDef *pdev, uint8_t ep_addr, uint8_t *pbuf, uint32_t size)
{
  hal_status_t hal_status;
  USBD_StatusTypeDef usb_status;
  UNUSED(pdev);

  hal_status = HAL_PCD_SetEndpointReceive(hpcd_USB_FS, ep_addr, pbuf, size);

  usb_status =  USBD_Get_USB_Status(hal_status);

  return usb_status;
}

/**
  * @brief  Transmits data over an endpoint.
  * @param  pdev: Device handle
  * @param  ep_addr: Endpoint number
  * @param  pbuf: Pointer to data to be sent
  * @param  size: Data size
  * @retval USBD status
  */
USBD_StatusTypeDef USBD_LL_Transmit(USBD_HandleTypeDef *pdev, uint8_t ep_addr, uint8_t *pbuf, uint32_t size)
{
  hal_status_t hal_status;
  USBD_StatusTypeDef usb_status;
  UNUSED(pdev);

  hal_status = HAL_PCD_SetEndpointTransmit(hpcd_USB_FS, ep_addr, pbuf, size);

  usb_status =  USBD_Get_USB_Status(hal_status);

  return usb_status;
}

/**
  * @brief  Opens an endpoint of the low level driver.
  * @param  pdev: Device handle
  * @param  ep_addr: Endpoint number
  * @param  ep_type: Endpoint type
  * @param  ep_mps: Endpoint max packet size
  * @retval USBD status
  */
USBD_StatusTypeDef USBD_LL_OpenEP(USBD_HandleTypeDef *pdev, uint8_t ep_addr, uint8_t ep_type, uint16_t ep_mps)
{
  hal_status_t hal_status;
  USBD_StatusTypeDef usb_status;
  UNUSED(pdev);

  hal_status = HAL_PCD_OpenEndpoint(hpcd_USB_FS, ep_addr, ep_mps, ep_type);

  usb_status =  USBD_Get_USB_Status(hal_status);

  return usb_status;
}

/**
  * @brief  Closes an endpoint of the low level driver.
  * @param  pdev: Device handle
  * @param  ep_addr: Endpoint number
  * @retval USBD status
  */
USBD_StatusTypeDef USBD_LL_CloseEP(USBD_HandleTypeDef *pdev, uint8_t ep_addr)
{
  hal_status_t hal_status;
  USBD_StatusTypeDef usb_status;
  UNUSED(pdev);

  hal_status = HAL_PCD_CloseEndpoint(hpcd_USB_FS, ep_addr);

  usb_status =  USBD_Get_USB_Status(hal_status);

  return usb_status;
}

/**
  * @brief  Returns the last transfered packet size.
  * @param  pdev: Device handle
  * @param  ep_addr: Endpoint number
  * @retval Recived Data Size
  */
uint32_t USBD_LL_GetRxDataSize(USBD_HandleTypeDef *pdev, uint8_t ep_addr)
{
  UNUSED(pdev);
  return HAL_PCD_EP_GetRxCount(hpcd_USB_FS, ep_addr);
}
