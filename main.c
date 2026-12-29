#include <stdint.h>
#include <string.h>

#include "util.h"

#include "SysClock.h"
#include "system_conf.h"
#include "scheduler_preemptive.h"
#include "tasks.h"
#include "FaultHandler.h"
#include "vector.h"
#include "timer.h"
#include "timer_app.h"
#include "can_app.h"

#include "stm32c5xx_ll_adc.h"

#include "main.h"

#define VDD 3.0 /* Volt */

#if 1
//typedef uint32_t t_reg96Bits[3];

typedef USB_DRD_PMABuffDescTypeDef t_usbBufArray[16];

#define DBG_PORTS \
	DBG_PORT(GPIO_TypeDef, gpioa, GPIOA) \
	DBG_PORT(GPIO_TypeDef, gpiob, GPIOB) \
	DBG_PORT(GPIO_TypeDef, gpioc, GPIOC) \
    DBG_PORT(GPIO_TypeDef, gpioe, GPIOE) \
	DBG_PORT(RCC_TypeDef, rcc, RCC) \
	DBG_PORT(FDCAN_GlobalTypeDef, can1, FDCAN1) \
	DBG_PORT(t_FDCAN_RamTypeDef, can1Ram, SRAMCAN_BASE) \
    DBG_PORT(USB_DRD_TypeDef, usb, USB_DRD_FS) \
    DBG_PORT(t_usbBufArray, usbBuff, USB_DRD_PMA_BUFF) \
	DBG_PORT(SysTick_Type, systick, SysTick) \
	DBG_PORT(TIM_TypeDef, tim2, TIM2) \
	DBG_PORT(ADC_TypeDef, adc1, ADC1) \
	DBG_PORT(SCB_Type, scb, SCB) \
	DBG_PORT(FPU_Type, fpu, FPU) \
	DBG_PORT(NVIC_Type, nvic, NVIC) \
	DBG_PORT(USART_TypeDef, uart1, USART1) \
    DBG_PORT(USART_TypeDef, uart2, USART2) \
    DBG_PORT(I2C_TypeDef, i2c1, I2C1) \
    DBG_PORT(DMA_Channel_TypeDef, dma10, LPDMA1_CH0) \
    DBG_PORT(DMA_Channel_TypeDef, dma11, LPDMA1_CH1) \
    DBG_PORT(DMA_Channel_TypeDef, dma12, LPDMA1_CH2) \
	DBG_PORT(FLASH_TypeDef, flash, FLASH) \
    DBG_PORT(uint16_t, packageDataRegister, (uint16_t * const)PACKAGE_BASE) \
    DBG_PORT(uint16_t, vRefCal, (int)LL_ADC_VREFINT_CAL_ADDR) \
    DBG_PORT(uint16_t, vT30Cal, (int)LL_ADC_TEMPSENSOR_CAL1_ADDR) \
    DBG_PORT(uint16_t, vT140Cal, (int)LL_ADC_TEMPSENSOR_CAL2_ADDR) \
  /* no more peripheries */

#if 0
    DBG_PORT(uint32_t, devId, (uint32_t * const)0x40015800) \
    DBG_PORT(const uint16_t * const, ts_cal1, &TS_CAL1) \
    DBG_PORT(const uint16_t * const, vrefint_cal, &VREFINT_CAL) \
    DBG_PORT(GPIO_TypeDef, gpiof, GPIOF) \
    DBG_PORT(TIM_TypeDef, tim3, TIM3) \
    DBG_PORT(TIM_TypeDef, tim14, TIM14) \
    DBG_PORT(DMA_TypeDef, dma1, DMA1) \
    DBG_PORT(DMA_Channel_TypeDef, dma1_1, DMA1_Channel1) \
    DBG_PORT(DMA_Channel_TypeDef, dma1_4, DMA1_Channel4) \
    DBG_PORT(DMA_Channel_TypeDef, dma1_5, DMA1_Channel5) \
    DBG_PORT(t_reg96Bits, uniqIdRegPtr1, (t_reg96Bits * const)UID_BASE) \
    DBG_PORT(SYSCFG_TypeDef, syscfg, SYSCFG) \
    DBG_PORT(USB_DRD_TypeDef, usbd, USB_DRD_FS) \
    //    DBG_PORT(USB_DRD_TypeDef, usb_drd_fs, USB_DRD_FS)
    //    DBG_PORT(USB_DRD_PMABuffDescTypeDef, usb_drd_pma_buff, USB_DRD_PMA_BUFF)
    //    DBG_PORT(const uint16_t * const, packageDataRegister, &PACKAGE_DATA)
    //    DBG_PORT(const t_reg96Bits * const, uniqIdRegPtr, &uniqIdReg)
#endif

#undef DBG_PORT
#define DBG_PORT(type, field, val) type * const field;

typedef struct {
    DBG_PORTS
}t_DBG_Ports;

#undef DBG_PORT
#define DBG_PORT(type, field, val) (type * const)val,

const t_DBG_Ports dbg_ports = {
	DBG_PORTS
};
#endif

t_dbgBuffer dbgBuffer;

/** \brief  Set Stack Pointer
    This function assigns the given value to the current Stack Pointer (SP).
    \param [in]    topOfStack  Process Stack Pointer value to set */
__attribute__( ( always_inline ) ) static __INLINE void __set_SP(uint32_t topOfStack)
{
  __ASM volatile ("MOV sp, %0\n" : : "r" (topOfStack) );
}

/** \brief  Get SP
    This function returns the current value of the SP register.
    \return               SP register value */
__attribute__( ( always_inline ) ) static __INLINE uint32_t __get_SP(void)
{
  uint32_t result;

  __ASM volatile ("MOV %0, sp" : "=r" (result) );
  return(result);
}

/** \brief  Get PC
    This function returns the current value of the PC register.
    \return               PC register value */
__attribute__( ( always_inline ) ) static __INLINE uint32_t __get_PC(void)
{
  uint32_t result;

  __ASM volatile ("MOV %0, pc" : "=r" (result) );
  return(result);
}

void RAM_StartCheck(void)
{
#define RAM_START_ADDR 0x20000000
#define RAM_END_ADDR   0x20001FFF
#define VECTOR_START_ADDR ((uint32_t *)RAM_START_ADDR)
#define NUM_VECTOR_NUMBER 32
#define VECTOR_END_ADDR (VECTOR_START_ADDR + NUM_VECTOR_NUMBER)
  uint32_t *ptr;
  uint32_t pc = __get_PC();
  if ((pc >= RAM_START_ADDR) && (pc < RAM_END_ADDR))
  { /* the program runs already in RAM */
    return;
  }
  for (ptr = VECTOR_START_ADDR; ptr < VECTOR_END_ADDR; ptr++)
  {
    if ((*ptr < RAM_START_ADDR) || (*ptr >= RAM_END_ADDR))
    {
      break;
    }
  }
  if (ptr == VECTOR_END_ADDR)
  { /* all vectors valid RAM-pointers -> start the RAM-function */
    __set_SP(*(uint32_t*)RAM_START_ADDR);
    typedef void (*t_func_ptr)(void);
    t_func_ptr RAM_main = (t_func_ptr)*(((uint32_t*)RAM_START_ADDR) + 1);
    RAM_main();
  }
}

int mainNoReturn(void)
{
  SCB->VTOR = (uint32_t)&ISR_VectorTable[0];

  SysClock_Init();

  memset((void*)0x2000E000, 0, 0x2000 - 128);
  TIM2_Init(); // used for general 32 bit timer with 1us resolution
  DBGMCU->APB1LFZR |= DBGMCU_APB1LFZR_DBG_TIM2_STOP; // stop TIM2 in debug mode

#if 0
  TIM14_Init(); // scheduler timer init

  DBG->APBFZ1 |= DBG_APB_FZ1_DBG_TIM3_STOP;
  DBG->APBFZ2 |= DBG_APB_FZ2_DBG_TIM14_STOP; /* stop scheduler timer */

  RCC->APBENR2 |= RCC_APBENR2_SYSCFGEN;
#endif

#if 0
  // MCO out is turned on
  GPIO_PortInit_AFOut(GPIOA, 8); /* Set Port A8 to AF */
  RCC->CFGR &= RCC_CFGR_MCO;
  RCC->CFGR |= RCC_CFGR_MCO_PLL; // MCO output is configured to PLL
#endif
  //RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;
  //AFIO->MAPR |= AFIO_MAPR_SWJ_CFG_JTAGDISABLE; /* disable JTAG, enable SWD - PA15, PB3, PB4: free; PA13, PA14: in use */

#if 0
  LED3_Init();
  LED3_Set(0);
  LED3_Set(1);
  LED3_Set(0);
  LED3_Set(1);
  LED3_Set(0);
  LED3_Set(1);
  LED4_Init();
  LED5_Init();
  LED6_Init();
  //PB13_Init();
  GPIO_PortInit_Analog(GPIOA, 0);
  GPIO_PortInit_Analog(GPIOA, 1);
  //GPIO_PortInit_AFOut(GPIOA,  8, 0); /* PA8  MCO */
  //BitfieldSet(RCC->CFGR, RCC_CFGR_MCOSEL_Pos, 4, RCC_MCO1SOURCE_SYSCLK);
  RCC->CFGR = (RCC->CFGR & (~RCC_CFGR_MCOSEL_Msk)) | RCC_MCO1SOURCE_SYSCLK;
  BitfieldSet(RCC->CFGR, RCC_CFGR_MCOPRE_Pos, 4, 3); // division by 8
#endif

  //ADC_HandlerInit();
  //UART2_Init();
  Task_Init();
  //TIM14_Init();
  //SchedulerPre_Init();
  //TIM14_CCR1_Set(TIM14_Cnt_Get() + TIM14_1ms); /* set the first scheduler interrupt to 1ms */
  //NVIC_EnableIRQ(TIM14_IRQn); /* enable TIM14 interrupt */
  //NVIC->IP[TIM14_IRQn] = 0x80; /* set TIM14 interrupt priority to medium */
  SysTick_Init();
  SchedulerPre_Init();
  NVIC_SetPriority(SysTick_IRQn, 8);  /* set Priority to middle for SysTick Interrupts */
  NVIC_SetPriority(SVCall_IRQn,  0); // set priority to lowest one
  NVIC_SetPriority(PendSV_IRQn,  (1<<__NVIC_PRIO_BITS) - 1); /* it shall be lower than the prio of the scheduler-timer interrupt */

  while (1)
  {
    //ADC_Handler();
    Task_Bgnd();
#if 0
    if (SysTick_GetCountFlag()) {
        static uint32_t ctr;
        if (ctr == 0) {
            static uint8_t led_val;
            GPIO_Set(GPIOA, 9, led_val);
            led_val = 1 - led_val;
            ctr = 1000;
        }
        ctr--;
    }
#endif
  }
}

void SysTick_Isr(void)
{
    if (SysTick_GetCountFlag()) {
        static uint16_t t_last;
        uint16_t t = getTimer_us();
        if (t_last == 0) { // first cycle - start the initial timer value
            t_last  = t;
        }else { // not the first cycle - check the elapsed time
#define T_1ms_in_us 1000
            if (((t - t_last) & 0xFFFF) > (2 * T_1ms_in_us))
              SchedulerPre_LostInterrupt();
            t_last = t_last + T_1ms_in_us;
        }
        if (t_last == 0)
            t_last = 1; // do not store the 0, because it has special meaning - init cycle

        SchedulerPre_TaskTableUpdate();
        SCB->ICSR = SCB_ICSR_PENDSVSET_Msk; /* activate PendSV handler */
        __ISB();
    }else
        CAT_Error(CAT_InvalidISR, (SCB->ICSR & 0x1FF) );
}

void NMI_Handler(void)
{
  if (FLASH->ECCDETR & FLASH_ECCDETR_ECCD)
  { /* the NMI was caused by a Flash ECC double-error (ECCD) */
    if (flashEccCallback() == HAL_OK) {
        //__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ECCD); /* Clear the ECCD flag */
        FLASH->ECCDETR = FLASH_ECCDETR_ECCD; /* Clear the ECCD flag */
        return; // it was handled by the flash handler
    }
  }
  CAT_Error(CAT_Exception_0, 1);
}

void ExceptionHandler_0(void)
{
  CAT_Error(CAT_Exception_0, 0);
}

void ExceptionHandler_1(void)
{
  if (SCB->CFSR & SCB_CFSR_NOCP_Msk)
      CAT_Error(CAT_NOCP, *(uint32_t*)(__get_SP() + 0x20));
  CAT_Error(CAT_Exception_1, SCB->CFSR);
}

void ExceptionHandler_2(void)
{
  CAT_Error(CAT_Exception_2, 0);
}

void ExceptionHandler_3(void)
{
  CAT_Error(CAT_Exception_3, 0);
}

void ExceptionHandler_4(void)
{
  CAT_Error(CAT_Exception_4, 0);
}

uint32_t tcnt0,tcnt1,tcnt2, ccr3_old, ccr3_new;
/* INTERRUPT */ void TIM14_ISR(void)
{
#if 0
    if (TIM14_SR_UIF_Get())
    {
      TIM14_SR_UIF_Reset();
      TIM14_UIF_Callback();
    }else
    if (TIM14_SR_CC1IF_Get())
    {
      TIM14_SR_CC1IF_Reset();
      TIM14_CC1IF_Callback();
    }else
#endif
    {
      CAT_Error(CAT_InvalidISR, (SCB->ICSR & 0x1FF) /*| ((TIM14->SR) << 16)*/);
    }
}

/* INTERRUPT */ void TIM3_ISR(void)
{
#if 0
  uint32_t tim3_sr = TIM3->SR & TIM3->DIER;
  if (tim3_sr & TIM_SR_UIF) // (TIM3_SR_UIF_Get())
  {
    TIM3_SR_UIF_Reset();
    TIM3_UIF_Callback();
  }else
  if (tim3_sr & TIM_SR_CC1IF) // (TIM3_SR_CC1IF_Get())
  {
    TIM3_SR_CC1IF_Reset();
    TIM3_CC1IF_Callback();
  }else
  if (tim3_sr & TIM_SR_CC2IF) // (TIM3_SR_CC2IF_Get())
  {
    TIM3_SR_CC2IF_Reset();
    TIM3_CC2IF_Callback();
  }else
  if (tim3_sr & TIM_SR_CC3IF) // (TIM3_SR_CC3IF_Get())
  {
    TIM3_SR_CC3IF_Reset();
    TIM3_SR_CC3OF_Reset();
    //TIM3_CC3IF_Callback();
  }else
   if (tim3_sr & TIM_SR_CC4IF) // (TIM3_SR_CC4IF_Get())
  {
    TIM3_SR_CC4IF_Reset();
    TIM3_SR_CC4OF_Reset();
    //TIM3_CC4IF_Callback();
  }else
#endif
  {
    CAT_Error(CAT_InvalidISR, (SCB->ICSR & 0x1FF) /* | ((TIM3->SR) << 16)*/ );
  }
}

#if 0
/* INTERRUPT */ void TIM4_ISR(void)
{
  if (TIM4_SR_UIF_Get())
  {
    TIM4_SR_UIF_Reset();
    TIM4_UIF_Callback();
  }else
  if (TIM4_SR_CC1IF_Get())
  {
    TIM4_SR_CC1IF_Reset();
    TIM4_CC1IF_Callback();
  }else
  if (TIM4_SR_CC3IF_Get())
  {
    TIM4_SR_CC3IF_Reset();
    TIM4_SR_CC3OF_Reset();
    TIM4_CC3IF_Callback();
  }else
   if (TIM4_SR_CC4IF_Get())
  {
    TIM4_SR_CC4IF_Reset();
    TIM4_SR_CC4OF_Reset();
    TIM4_CC4IF_Callback();
  }else
  {
    CAT_Error(CAT_InvalidISR, (SCB->ICSR & 0x1FF) | ((TIM4->SR) << 16));
  }
}
#endif

void ISR_Invalid0(void)
{
  CAT_Error(CAT_InvalidISR, 1000 + (SCB->ICSR & 0x1FF));
}

void ISR_Invalid1(void)
{
  CAT_Error(CAT_InvalidISR, 2000 + (SCB->ICSR & 0x1FF));
}

void ISR_Invalid2(void)
{
  CAT_Error(CAT_InvalidISR, 3000 + (SCB->ICSR & 0x1FF));
}

void ISR_Invalid3(void)
{
  CAT_Error(CAT_InvalidISR, 4000 + (SCB->ICSR & 0x1FF));
}

void ISR_Invalid(void)
{
  CAT_Error(CAT_InvalidISR, (SCB->ICSR & 0x1FF));
}

extern void svc_ret(void);
void svc_ret(void)
{
  /*
   * FPU handling
   */
    __ASM("LDR r1,=(0xE000EF34)"); // address of FPU->FPCCR
    __ASM("LDR r2,[r1]"); // r1 = FPU->FPCCR - store lazy stacking info
    __ASM("PUSH {r2}");
    __ASM("LDR r0,=(0) \n"
          "MSR CONTROL, r0"); // disable FPU to save RAM - do not reserve stack for FPU registers
    __ASM("SVC #0");
}

/* INTERRUPT */ void PendSV_Handler(void)
{
  //PendSV_Ctr++;
  __ASM("LDR r3,=(1 << 24)");
  __ASM("LDR r2,=SchedulerPre_TaskManagement"); /* address of the QK scheduler (new pc) */
  __ASM("LDR r1,=svc_ret"); /* return address after the call (new lr) */
  __ASM("PUSH {r1-r3,lr}"); /* push xpsr,pc,lr */
  __ASM("SUB sp,sp,#(4*4)"); /* don't care for r12,r3,r2,r1 */
  __ASM("PUSH {r0}"); /* push the prio argument (new r0) */
  asm("BX %0" : : "r" (0xFFFFFFF9));
}

/* INTERRUPT */ void SVC_Handler(void)
{
  __ASM("ADD sp,sp,#(8*4)"); // remove one 8-register exception frame
  /* return to the preempted task */
  __ASM("pop {r1,lr}");
  __ASM("LDR r3,=(0xE000EF34)"); // address of FPU->FPCCR
  __ASM("STR r1,[r3]"); // r4 -> FPU->FPCCR - restore lazy stacking info
  __ASM("BX lr"); /* exception-return to the interrupted process */
}
