#ifndef _GPIO_APP_H_
#define _GPIO_APP_H_

#include <stdint.h>

#include "gpio.h"

#define GPIO_PORT(port, pin) port
#define GPIO_PIN(port, pin)  pin

#define PIN_AN0 GPIOA, 0
#define PIN_AN1 GPIOA, 1
#define PIN_USART2_TX GPIOA, 2, 7
#define PIN_USART2_RX GPIOA, 3, 7
//#define PIN_USART1_TX GPIOA, 6, 7
#define PIN_AN6 GPIOA, 6
//#define PIN_USART1_RX GPIOA, 6, 7
#define PIN_AN7 GPIOA, 7

//#define PIN_USB_DM_PU     GPIOA,  8
//#define PIN_SSD1306_SCL GPIOA,  8, 9
#define PIN_USART1_TX   GPIOA,  9, 7
#define PIN_USART1_RX   GPIOA, 10, 7

#define PIN_USB_DM        GPIOA, 11
//#define PIN_USART2_TX   GPIOA, 11, 4
#define PIN_USB_DP        GPIOA, 12
//#define PIN_USART2_RX   GPIOA, 12, 4
//#define PIN_SSD1306_SDA GPIOA, 12, 8 /* only for STM32C542 ??? */
//#define PIN_USART1_TX   GPIOA, 15, 11

//#define PIN_USB_DP_PU     GPIOB,  0
//#define PIN_USART2_TX   GPIOB,  0, 7
//#define PIN_USART2_RX   GPIOB,  1, 7
//#define PIN_USART1_TX   GPIOB,  3, 11
//#define PIN_USART1_RX   GPIOB,  4, 11

#define PIN_CAN_RX      GPIOB,  5, 9
#define PIN_CAN_TX      GPIOB,  6, 9
//#define PIN_SSD1306_SCL   GPIOB,  6,  4
//#define PIN_USART1_TX   GPIOB,  6,  7
//#define PIN_SSD1306_SDA   GPIOB,  7,  4
//#define PIN_USART1_RX   GPIOB,  7,  7
#define PIN_CAN_STB     GPIOB,  7

//#define PIN_USART2_TX   GPIOB, 10, 7

#define PIN_LEDG     GPIOB, 12
#define LEDG_PORT    GPIOB
#define LEDG_PIN_NUM 12

#define PIN_LEDY     GPIOB, 13
#define LEDY_PORT    GPIOB
#define LEDY_PIN_NUM 13

#define PIN_LEDR     GPIOB, 14
#define LEDR_PORT    GPIOB
#define LEDR_PIN_NUM 14
//#define PIN_USART1_TX GPIOB, 14, 4
//#define PIN_USART1_RX GPIOB, 15, 4

//#define PIN_USART2_RX   GPIOC,  4, 7
//#define PIN_USART2_TX   GPIOC, 10, 7
//#define PIN_USART2_RX   GPIOC, 11, 7
#define PIN_PWM_DEMO GPIOC, 14,  2

#if TARGET_ECU == TARGET_ECU_STM32F0DISCOVERY
/* port definition for STM32F0-discovery board */
#define LED3_PORT GPIOC
#define LED3_PIN_NUM 9
#define LED4_PORT GPIOC
#define LED4_PIN_NUM 8

#elif TARGET_ECU == TARGET_ECU_STM32F103C8_ARDUINO
/* port definition for STM32F103C8 Arduino board */
#define LED3_PORT GPIOC
#define LED3_PIN_NUM 13

#elif (TARGET_ECU == TARGET_ECU_STM32C542) || (TARGET_ECU == TARGET_ECU_STM32C562)
/* port definition for STM32G030 LQFP64 board */
//#define LED3_PORT GPIOA
//#define LED3_PIN_NUM 9

#elif TARGET_ECU == TARGET_ECU_STM32G030
/* port definition for STM32G030 TSSOP20 board */
#define LED3_PORT GPIOA
#define LED3_PIN_NUM 3

#elif TARGET_ECU == TARGET_ECU_STM32G0B1
/* port definition for STM32G030 LQFP64 board */
#define LED3_PORT GPIOC
#define LED3_PIN_NUM 6
#define LED4_PORT GPIOA
#define LED4_PIN_NUM 2

#elif TARGET_ECU == TARGET_ECU_STM32F4DISCOVERY
/* port definition for STM32F4-discovery board */
#define LED3_PORT GPIOD
#define LED3_PIN_NUM 13
#define LED4_PORT GPIOD
#define LED4_PIN_NUM 12
#define LED5_PORT GPIOD
#define LED5_PIN_NUM 14
#define LED6_PORT GPIOD
#define LED6_PIN_NUM 15

#else
#error "Error: TARGET_ECU is invalid!"
#endif

#define LED_OFF 0

#define PB13_PORT GPIOB
#define PB13_PIN_NUM 13

#define LEDx_Init(x) \
  static inline void LED##x##_Init(void)\
  { \
    GPIO_PortInit_Out(LED##x##_PORT, LED##x##_PIN_NUM, LED_OFF); \
  }

#define LEDx_Set(x) \
  static /*inline*/ void LED##x##_Set(uint8_t val) \
  { \
    if (val) \
    { \
      LED##x##_PORT->ODR |= (1 << LED##x##_PIN_NUM); \
    }else \
    { \
      LED##x##_PORT->ODR &= ~(1 << LED##x##_PIN_NUM); \
    } \
  }

#define LEDx_Get(x) \
  static /*inline*/ uint8_t LED##x##_Get(void) \
  { \
      return (((LED##x##_PORT->ODR) >> LED##x##_PIN_NUM) & 1); \
  }

LEDx_Init(R)
LEDx_Set(R)
//LEDx_Get(R)

LEDx_Init(Y)
LEDx_Set(Y)
//LEDx_Get(Y)

LEDx_Init(G)
LEDx_Set(G)
//LEDx_Get(G)

#ifdef LED3_PORT
LEDx_Init(3)
LEDx_Set(3)
LEDx_Get(3)
#else
#define LED3_Init() {/* do nothing */}
#define LED3_Set(x) {/* do nothing */}
#endif

#ifdef LED4_PORT
LEDx_Init(4)
LEDx_Set(4)
#else
#define LED4_Init() {/* do nothing */}
#define LED4_Set(x) {/* do nothing */}
#endif

#ifdef LED5_PORT
LEDx_Init(5)
LEDx_Set(5)
#else
#define LED5_Init() {/* do nothing */}
#define LED5_Set(x) {/* do nothing */}
#endif

#ifdef LED6_PORT
LEDx_Init(6)
LEDx_Set(6)
#else
#define LED6_Init() {/* do nothing */}
#define LED6_Set(x) {/* do nothing */}
#endif

#if 0
static inline void PB12_Init(void)
{
  GPIO_PortInit_Out(GPIOB, 12);
}

static inline void PB12_Set(uint32_t val)
{
  if (val)
  {
    GPIOB->ODR |= (1 << 12);
  }else
  {
    GPIOB->ODR &= ~(1 << 12);
  }
}
#endif

#if 0
static inline void PB13_Init(void)
{
  GPIO_PortInit_Out(PB13_PORT, PB13_PIN_NUM);
}

static inline uint16_t PB13_Get(void)
{
  return (PB13_PORT->IDR & (1 << PB13_PIN_NUM)); // does not work
}

static inline void PB13_Set(uint32_t val)
{
  if (val)
  {
    PB13_PORT->ODR |= (1 << PB13_PIN_NUM);
  }else
  {
    PB13_PORT->ODR &= ~(1 << PB13_PIN_NUM);
  }
}
#endif

//#define PORT_TEST_PORT GPIOF, 0
#ifdef PORT_TEST_PORT
static inline void portTest(void)
{
    GPIO_PortInit_Out(PORT_TEST_PORT);
    GPIO_Set(PORT_TEST_PORT, 0);
    wait_us_rough(10);
    GPIO_Set(PORT_TEST_PORT, 1);
    wait_us_rough(10);
    GPIO_Set(PORT_TEST_PORT, 0);
    wait_us_rough(10);
    GPIO_Set(PORT_TEST_PORT, 1);
    wait_us_rough(10);
    GPIO_PortInit_In(PORT_TEST_PORT); // restore back the port to init state
}
#endif /* PORT_TEST_PORT */

#endif /* _GPIO_APP_H_ */
