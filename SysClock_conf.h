#ifndef _SYSCLOCK_CONF_H_
#define _SYSCLOCK_CONF_H_

#include "FaultHandler.h"

#define HSIDIV_REG 1 // div by 2

#define f_HSE_Hz 16000000
//#define f_LSE_Hz 32768
//#define f_PSI_Hz 100000000 or 144000000 or 160000000
#define f_PSI_Hz 144000000
#define f_SYSCLK_Hz 48000000
#define f_HCLK_Hz 24000000 /* AHB */
#define f_PCLK1_Hz 24000000 // APB1 - rcc_pclk1
#define f_PCLK2_Hz 24000000 // APB2 - rcc_pclk2
#define f_PCLK3_Hz 24000000 // APB3 - rcc_pclk3
//#define f_TIMPCLK_Hz 8000000
//#define f_TIMXCLK_Hz 72000000
//#define f_TIM1CLK_Hz 72000000
#define f_ADCCLK_Hz 12000000
#define f_RTCCLK_Hz 32768

#define HSI_ON 1
#define HSE_ON (defined(f_HSE_Hz) ? 1 : 0)
#define HSE_BYP 0

//#define PSIREFSRC 0 // LL_RCC_PSISOURCE_HSE or LL_RCC_PSISOURCE_LSE or LL_RCC_PSISOURCE_HSIDIV18
#define PSIREFSRC LL_RCC_PSISOURCE_HSE
#define PSISRC LL_RCC_PSIREF_16MHZ
#define PISFREQ LL_RCC_PSIFREQ_144MHZ

#define PSIDIV3ON 1 /* this enables the PSIDIV3 clock generation */

#define RCC_CFGR2_SW_VAL LL_RCC_SYS_CLKSOURCE_HSIDIV3

#define HPRE_REG  0b1000 // AHB prescaler
#define PPRE1_REG 0b000
#define PPRE2_REG 0b000
#define PPRE3_REG 0b000
//#define ADCPRE_REG 2

#define f_USBCLK_Hz 48000000
//#define USB_CLOCK_SEL RCC_CCIPR2_USBSEL_

#define LATENCY_VAL 3
#define PRFTBE_REG 1
#define HLFCYA_REG 0
#define FLASH_ACR (FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY)

#define HSI_STARTUP_TIMEOUT 5000
#define HSE_STARTUP_TIMEOUT 5000

#define HSI_STARTUP_DEBUG(x) /* do nothing */
#define HSE_STARTUP_DEBUG(x) /* do nothing */
#define PSI_STOP_DEBUG(x) /* do nothing */
#define PSI_STARTUP_DEBUG(x) /* do nothing */
#define PSI_DIV3_STARTUP_DEBUG(x) /* do nothing */
#define SYSCLK_SET_DEBUG(x) /* do nothing */


#define HSI_STARTUP_ERROR() CAT_Error(CAT_HSI_Init, 0)
/* If HSE fails to start-up, the application will have wrong clock
   configuration. User can add here some code to deal with this error */
#if 0
#define HSE_STARTUP_ERROR(data) CAT_Error(CAT_HSE_Init, data)
#else
#include "debug.h"
#define HSE_STARTUP_ERROR(data) DBG_SET(clockHseInitError, 1)
#endif

#define SYSTICK_RELOAD_VAL ((f_CortexSystemTimer_Hz) / 1000) /* 1 ms */
#define RCC_CCIPR2_SYSTICKSEL_INIT LL_RCC_SYSTICK_CLKSOURCE_HCLKDIV8
#define SYSTICK_CTRL_VAL   SysTick_CTRL_CLKSOURCE_EXTERNAL | \
                           SysTick_CTRL_TICKINT_Msk     |  \
                           SysTick_CTRL_ENABLE_Msk

#endif /* _SYSCLOCK_CONF_H_ */
