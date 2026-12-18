#include "stm32c5xx_hal_i2c.h"
#include "stm32c5xx_ll_rcc.h"

#include "gpio_app.h"
#include "bitfield_lib.h"
#include "u32_to_hexstring.h"
#include "timer_app.h"

#include "ssd1306.h"
#include "fonts.h"
#include "ZxSpectrum_charSet.h"

#include "display.h"


hal_i2c_handle_t ssd1306_i2c;
#define SSD1306_I2C I2C1

/* Write command */
#define SSD1306_WRITECOMMAND(command)      ssd1306_I2C_Write(SSD1306_I2C_ADDR, 0x00, (command))
/* Write data */
#define SSD1306_WRITEDATA(data)            ssd1306_I2C_Write(SSD1306_I2C_ADDR, 0x40, (data))

static void HAL_I2C_ErrorHandler(void)
{

}

hal_status_t HAL_I2C_IsDeviceReady(hal_i2c_handle_t *hi2c, uint16_t DevAddress, uint32_t Trials, uint32_t Timeout);
/**
  * @brief  Checks if target device is ready for communication.
  * @note   This function is used with Memory devices
  * @param  hi2c Pointer to a I2C_HandleTypeDef structure that contains
  *                the configuration information for the specified I2C.
  * @param  DevAddress Target device address: The device 7 bits address value
  *         in datasheet must be shifted to the left before calling the interface
  * @param  Trials Number of trials
  * @param  Timeout Timeout duration
  * @retval HAL status
  */
hal_status_t HAL_I2C_IsDeviceReady(hal_i2c_handle_t *hi2c, uint16_t DevAddress, uint32_t Trials, uint32_t Timeout)
{
    //BitfieldSet(SSD1306_I2C->CR2, I2C_CR2_SADD_Pos, 10, DevAddress);
    //SSD1306_I2C->CR2 |= I2C_CR2_START;
    //LL_I2C_HandleTransfer(SSD1306_I2C, DevAddress, 0, 0, LL_I2C_MODE_AUTOEND, LL_I2C_GENERATE_STOP);
    (void)Trials;
    return HAL_I2C_MASTER_PollForSlaveReady(hi2c, DevAddress, Timeout);
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */
    GPIO_PortInit_AFPU(PIN_SSD1306_SCL); /* PB6  I2C1.SCL */
    GPIO_PortInit_AFPU(PIN_SSD1306_SDA); /* PB7 I2C1.SDA */
    NVIC_SetPriority(I2C1_EV_IRQn, 8);  /* set Priority to middle interrupt */
    NVIC_EnableIRQ(I2C1_EV_IRQn);

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  RCC->APB1LENR |= RCC_APB1LENR_I2C1EN ;
  //#define I2C1SEL (RCC_CCIPR2_I2C1SEL_0 | RCC_CCIPR2_I2C1SEL_1)
  #define I2C1SEL (LL_RCC_I2C1_CLKSOURCE_PCLK1 >> RCC_CCIPR2_I2C1SEL_Pos)
  BitfieldSet(RCC->CCIPR2, RCC_CCIPR2_I2C1SEL_Pos, 2, I2C1SEL);
  if (HAL_I2C_Init(&ssd1306_i2c, HAL_I2C1) != HAL_OK)
      HAL_I2C_ErrorHandler();
  //ssd1306_i2c.Init.ClockSpeed = 400000;
  //ssd1306_i2c.Init.DutyCycle = I2C_DUTYCYCLE_2;
  //LL_I2C_SetTiming(SSD1306_I2C, LL_I2C_CONVERT_TIMINGS(0, 10, 4, 15, 32));
  //ssd1306_i2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  //LL_I2C_SetMasterAddressingMode(SSD1306_I2C, LL_I2C_ADDRESSING_MODE_7BIT);
  //ssd1306_i2c.Init.OwnAddress1 = 0;
  //ssd1306_i2c.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  //ssd1306_i2c.Init.OwnAddress2 = 0;
  //ssd1306_i2c.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  //ssd1306_i2c.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

  //I2C1->CR1 = I2C_CR1_SWRST;
  RCC->APB1LRSTR |= RCC_APB1LRSTR_I2C1RST;
  //I2C1->CR1 &= ~I2C_CR1_SWRST;
  RCC->APB1LRSTR &= ~RCC_APB1LRSTR_I2C1RST;

  static const hal_i2c_config_t ssd1306_config = {
          //.timing = LL_I2C_CONVERT_TIMINGS(0, 10, 4, 15, 32),
          //.timing = LL_I2C_CONVERT_TIMINGS(12, 2, 2, 8, 8),
          .timing = LL_I2C_CONVERT_TIMINGS(0, 2, 1, 12, 42),
          .own_address1 = 1,
          .addressing_mode = LL_I2C_ADDRESSING_MODE_7BIT,
  };
  HAL_I2C_SetConfig(&ssd1306_i2c, &ssd1306_config);
  LL_I2C_Enable(SSD1306_I2C);

  /* USER CODE BEGIN I2C1_Init 2 */
  if (SSD1306_Init() != 1) {
      CAT_Error(CAT_NoDisplay, SSD1306_I2C_ADDR);
  }
  SSD1306_ON();
  /* USER CODE END I2C1_Init 2 */
}

void I2C1_EV_ISR(void)
{
    extern hal_i2c_handle_t ssd1306_i2c;
    HAL_I2C_EV_IRQHandler(&ssd1306_i2c);
}

void displayInit(void) {
    MX_I2C1_Init();
    SSD1306_Fill(SSD1306_COLOR_WHITE);
}

void displayTask500ms(void) {
    static uint8_t sec = 16;
    switch (sec) {
        case 16:
            break;
        case 15:
        case 14:
            SSD1306_Fill(SSD1306_COLOR_BLACK);
            break;
        case 13:
        case 12:
        case 11:
            SSD1306_DrawCircle(32, 32, 16, SSD1306_COLOR_WHITE);
            break;
        case 10:
        case 9:
            SSD1306_GotoXY(0,0);
            SSD1306_Puts("Hello", &Font_7x10, SSD1306_COLOR_WHITE);
            break;
        case 8:
            SSD1306_GotoXY(0, 12);
            SSD1306_Puts("World", &Font_16x26, SSD1306_COLOR_WHITE);
            SSD1306_UpdateScreen();
            break;
        case 7:
        case 6:
            break;
        case 5:
        case 4:
        case 3:
        case 2:
            SSD1306_Fill(SSD1306_COLOR_BLACK);
            SSD1306_DrawLine(0, 0, 127, sec * 12 + 3, SSD1306_COLOR_WHITE);
            SSD1306_DrawLine(0, 63 - sec * 12 , 127, 0, SSD1306_COLOR_WHITE);
            break;
        default:
            if (!sec) {
                static uint8_t ctr;
                static uint32_t dtFiltered;
                SSD1306_GotoXY(0, 38);
                char buf[16] = "t=? ??????";
                buf[2] = toHexDigit(ctr & 0x0F);
                U32_to_DecString(buf +  4, 6, dtFiltered, ' ');
                uint16_t t0 = getTimer_us();
                SSD1306_Puts(buf, &Font_11x18, SSD1306_COLOR_WHITE);
                uint16_t t1 = getTimer_us();
                uint16_t dt = t1 - t0;
                if (dtFiltered == 0)
                    dtFiltered = dt;
                else
                    dtFiltered = ((dtFiltered * 7) + dt) / 8;
                ctr++;
            }
            break;
    }
    if (sec > 0)
        sec--;
    else
        sec = 1;
    {
        extern uint16_t vCore;
        char buf[] = "Ucore=xxxx";
        U32_to_DecString(buf +  6, 4, vCore / 10, ' ');
        SSD1306_GotoXY(0, 0);
        SSD1306_Puts(buf, &Font_7x10, SSD1306_COLOR_WHITE);
    }
    {
        static uint8_t ctr;
        char buf[] = "ZX-Spectrum=xxxx";
        U32_to_DecString(buf +  12, 4, ctr, ' ');
        ctr++;
        SSD1306_GotoXY(0, 8);
        SSD1306_Puts(buf, &Font_8x8_ZxSpectrum, SSD1306_COLOR_WHITE);
    }
    {
        char buf[] = {'=', 126, 127, 'A', 0};
        SSD1306_GotoXY(0, 16);
        SSD1306_Puts(buf, &Font_7x10, SSD1306_COLOR_WHITE);
        //SSD1306_Puts(buf, &Font_8x8_ZxSpectrum, SSD1306_COLOR_WHITE);
    }
}

void displayTaskBgnd(void) {
    SSD1306_UpdateScreenLine();
}
