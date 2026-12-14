#include <string.h>
#include <stdint.h>

#include "eeprom_emul_core.h"

#include "timer.h"

#include "usbd_conf.h"

#if 0

#include "SysClock.h"
#include "debug.h"
#include "scheduler_preemptive.h"
#include "version.h"
#include "u32_to_hexstring.h"
#include "adc_app.h"
#include "dma.h"

#ifdef f_USBCLK_Hz
#include "usbd_conf.h"
#endif

#endif

#include "gpio_app.h"
#include "FaultHandler.h"
#include "uart.h"
#include "queue.h"
#include "timer_app.h"
#include "u32_to_hexstring.h"
#include "adc.h"
#include "adc_app.h"
#include "util.h"

#include "display.h"

#include "tasks.h"

uint8_t uart1RxBuffer[128];
//uint8_t uart1TxBuffer[128];
QUEUE_CREATE(uart1TxQueue, 127);
char uart1TxOverflowCtr1;

QUEUE_CREATE(uart2TxQueue, 127);
QUEUE_CREATE(uart2RxQueue, 127);

#if 0
hal_flash_handle_t flash;
hal_crc_handle_t crc;

static const ee_object_t object = {
    .f_object = &flash,
    .crc_object = &crc,
};

hal_status_t flashEccCallback(void)
{
    return flash.p_ecc_error_cb(&flash, 0);
}

volatile ee_status eeState;
#else
hal_status_t flashEccCallback(void)
{
    return HAL_ERROR;
}
#endif

static uint8_t startCtr;

uint32_t SystemCoreClock;
const uint8_t  AHBPrescTable[16];    /*!< AHB prescalers table values */
const uint8_t  APBPrescTable[8];     /*!< APB prescalers table values */

void Task_Init(void)
{
#ifdef PIN_USB_DP_PU
    {
        USB_DRD_FS->BCDR &= ~(USB_BCDR_DPPU_DPD);
        GPIO_PortInit_OC(PIN_USB_DP_PU, 1);
        GPIO_Set(PIN_USB_DP_PU, 0);
        GPIO_Set(PIN_USB_DP_PU, 1);
        GPIO_Set(PIN_USB_DP_PU, 0);
        GPIO_Set(PIN_USB_DP_PU, 1);
        GPIO_Set(PIN_USB_DP_PU, 0);
        GPIO_Set(PIN_USB_DP_PU, 1);
    }
#endif

    SCB_EnableFPU();
#if 0
    HAL_FLASH_Init(&flash, HAL_FLASH);
    HAL_CRC_Init(&crc, HAL_CRC);
    EE_Init(&object, EE_CONDITIONAL_ERASE);

    {
        eeState = EE_ReadVariable8bits(1, &startCtr);
        startCtr++;
        eeState = EE_WriteVariable8bits(1, startCtr);
    }
#endif
    displayInit();

#if 0
    HAL_UpdateCoreClock(); // this enables the SysTick ISR, which is used for scheduler, but it's not yet initialized
#else
    SystemCoreClock = HAL_RCC_GetHCLKFreq();
#endif
    USB_task_init();

    queueInit(&uart1TxQueue);
    UART1_Init(9600);

    queueInit(&uart2TxQueue);
    queueInit(&uart2RxQueue);
    UART2_Init(115200);

    LEDR_Init();
    LEDY_Init();
    LEDG_Init();

    TIM12_Init();
    GPIO_PortInit_AFOut(PIN_PWM_DEMO); /* PC14 TIM12.CH1 */

    ADC_Init();
    GPIO_PortInit_Analog(PIN_AN0);
    GPIO_PortInit_Analog(PIN_AN1);
    GPIO_PortInit_Analog(PIN_AN6);
    GPIO_PortInit_Analog(PIN_AN7);

#if 0
    DMA_Init(DMA1);


    TIM3_Init();

    ADC_HandlerInit();

    #ifdef f_USBCLK_Hz
    USB_task_init();
    #endif
#endif
}

static void UART_TX(const void *ptr, uint8_t len)
{
#if 0
    uint32_t written = queueWrite(&uart1TxQueue, ptr, len);
    if (written != len)
        uart1TxOverflowCtr1++;
#else
    static char usart1AbrfSentState = 0;
    if (usart1AbrfSentState == 0)
    {
        if (USART1->ISR & USART_ISR_ABRF_Msk)
        {
            usart1AbrfSentState = 1;
            uint8_t msg[] = {'\n', '\r', 'A', '?', '?', '\n', '\r'};
            msg[3] = ((USART1->ISR & USART_ISR_ABRF_Msk) ? '1' : '0');
            msg[4] = ((USART1->ISR & USART_ISR_ABRE_Msk) ? '1' : '0');
            UART_TX(msg, sizeof(msg));
        }else{
            uint8_t c = 'U';
            UART1_TX_Queue(&c, 1);
        }
    }else{
        UART1_TX_Queue(ptr, len);
    }
#endif
}

uint8_t UART1_TxOverrun;

typedef float float32_t;

volatile float32_t v1 = 8.888;

int errCtr;

void Task_Bgnd(void)
{
#if UART1_DMA == 0
    uint8_t data;
    char len = queueRead(&uart1TxQueue, &data, 1);
    if (len)
    {
        UART1_TX(&data, 1);
    }
#endif
    {
        uint32_t t = TIM2_Cnt_Get();
        float32_t temp = v1;
        while((TIM2_Cnt_Get() - t) < 2200) {
        }
        if (fabsf(v1 - temp) > 0.001f)
            errCtr++;
        while((TIM2_Cnt_Get() - t) < 22000) {
        }
        if (fabsf(v1 - temp) > 0.001f)
            errCtr++;
    }
    displayTaskBgnd();
}

void Task_1ms(void)
{
#ifdef f_USBCLK_Hz
  USB_task_1ms();
#endif
  /*PB13_Set(!PB13_Get());*/ /* toggling debug port */
  {
    static uint16_t t_ug;
    if (t_ug < 500)
    {
        t_ug++;
    }
    volatile float32_t var = 3.0f;
    var++;
    var--;
    var = (var * 2.2f) / 4.5f;
  }
  UART2_TxDma_Poll();
  UART2_RxDma_Poll();
}

uint32_t HAL_GetTick(void)
{
    static uint32_t tickLast; // upper 16 bits: offset, lower 16 bits: counter
    uint32_t  tick = getTimer_us() / 1000;
    uint32_t  tickLow = tick & 0x0000FFFF;
    if (tickLow < (tickLast & 0x0000FFFF)) {
        tickLast += 0x10000; // overflow had happen
    }
    uint32_t offset = tickLast & 0xFFFF0000;
    uint32_t halTick_1ms = offset + tickLow;
    tickLast = halTick_1ms;
    return halTick_1ms;
}

void HAL_Delay(uint32_t delay)
{
    const uint32_t tStart = HAL_GetTick();
    const uint32_t tEnd = tStart + delay;
    while (HAL_GetTick() < tEnd) {
        // do nothing
    }
}

void HAL_IncTick(void)
{
}

uint32_t dt;
uint32_t t_last;
uint16_t dt12;
#define T12_SIZE 64
struct {
	uint16_t t0;
	uint16_t t1;
	uint16_t dt;
}dbgT12[T12_SIZE];

volatile float32_t v0 = 3.3333;

void Task_10ms(void)
{
	uint32_t t = TIM2_Cnt_Get();
	if (t_last != 0) {
		uint32_t dtCurrent = t - t_last;
		if (dt == 0)
			dt = dtCurrent;
		else {
#define DT_FILTER 8
			dt = ((dt * (DT_FILTER - 1)) + dtCurrent) / DT_FILTER;
		}
	}
	t_last = t;

    {
       float32_t temp = v0;
        __NOP();
        while((TIM2_Cnt_Get() - t) < 2200) {
        }
        __NOP();
        while(fabsf(v0 - temp) > 0.001f);
    }

	{
		t = TIM2_Cnt_Get();
		uint16_t t12 = TIM12_Cnt_Get();
		while((TIM2_Cnt_Get() - t) < ((1000000 / TIM12_FREQ) / 2)) {
		}
		uint16_t t12New = TIM12_Cnt_Get();
		uint16_t dtCurrent = (t12New << 8) - (t12 << 8);
		dt12 = ((dt12 * (DT_FILTER - 1)) + dtCurrent) / DT_FILTER;
		{
			static uint8_t t12Idx;
			dbgT12[t12Idx].t0 = t12;
			dbgT12[t12Idx].t1 = t12New;
			dbgT12[t12Idx].dt = dtCurrent;
			t12Idx++;
			if (t12Idx == T12_SIZE)
				t12Idx = 0;
		}
	}
	{
		static uint8_t pwm;
		TIMx_CCRy_Set(TIM12, 0, pwm);
		pwm++;
	}
	{
        uint8_t usbRxBuf;
        if (usbRx(&usbRxBuf, sizeof(usbRxBuf)) > 0) {
            static uint8_t ctr;
            uint8_t data[] = "Rec ? CTR=xx ADC=xxx Err=xxxxxxxx St=xxxxxxxx\n\r";
            if (usbRxBuf == '1')
            {
              data[4] = '1';
            }else if (usbRxBuf == '0')
            {
              data[4] = '0';
            }else
            {
              data[4] = 'X';
            }
            data[10] = toHexDigit((ctr >> 4) & 0x0F);
            data[11] = toHexDigit((ctr     ) & 0x0F);
            ctr++;

            {
                uint16_t ADCValue = ADC_values_raw[1];
                data[17] = toHexDigit((ADCValue >> 8) & 0x0F);
                data[18] = toHexDigit((ADCValue >> 4) & 0x0F);
                data[19] = toHexDigit((ADCValue     ) & 0x0F);
            }

            //bin2Hex32(&data[25], HAL_ADC_GetError(&hadc1));
            //bin2Hex32(&data[38], HAL_ADC_GetState(&hadc1));
            usbTx(data, sizeof(data) - 1);
        }
	}
}

typedef enum
{
  e_Pulse_ShortHigh,
  e_Pulse_ShortLow,
  e_Pulse_LongHigh,
  e_Pulse_LongLow,
}e_PulseType;

uint32_t uart2TxOverrun;

void Task_500ms(void)
{
	static const e_PulseType pulseConfig[] =
	{
		e_Pulse_LongLow,
		e_Pulse_ShortHigh, e_Pulse_ShortLow,
		e_Pulse_ShortHigh, e_Pulse_ShortLow,
		e_Pulse_ShortHigh, e_Pulse_ShortLow,
		e_Pulse_LongHigh, e_Pulse_ShortLow,
		e_Pulse_LongHigh, e_Pulse_ShortLow,
		e_Pulse_LongHigh, e_Pulse_ShortLow,
		e_Pulse_ShortHigh, e_Pulse_ShortLow,
		e_Pulse_ShortHigh, e_Pulse_ShortLow,
		e_Pulse_ShortHigh, e_Pulse_ShortLow,
	};
	static uint8_t pulseIdx = 0;
	static uint8_t pulseTimer = 0;
	if (pulseTimer == 0)
	{
		if (pulseIdx < ((sizeof(pulseConfig)/sizeof(pulseConfig[0])) - 1))
		{
			pulseIdx++;
		}else
		{
			pulseIdx = 0;
		}
		switch(pulseConfig[pulseIdx])
		{
		case e_Pulse_ShortHigh:
		  LED3_Set(0);
		  pulseTimer = 0;
			break;
		case e_Pulse_ShortLow:
		  LED3_Set(1);
		  pulseTimer = 0;
			break;
		case e_Pulse_LongHigh:
		  LED3_Set(0);
		  pulseTimer = 2;
			break;
		case e_Pulse_LongLow:
		  LED3_Set(1);
		  pulseTimer = 2;
			break;
		default:
      CAT_Error(CAT_VarInvalidValue, 0);
      break;
		}
	}else
	{
		pulseTimer--;
	}
#if 0
    {
        static uint8_t rxIdx = 0;
        uint8_t len = UART1_RX(uart1RxBuffer + rxIdx, sizeof(uart1RxBuffer) - rxIdx);
        if (len > 0) {
            rxIdx = rxIdx + len;
            if (rxIdx >= sizeof(uart1RxBuffer))
                rxIdx  = 0;
        }
    }
#endif
    {
        char adcData[] = "ADCxxxxxxxxxxxxxxxx\r\n";
        U32_to_HexString(adcData +  3, 4, ADC_values_raw[0], '0');
        U32_to_HexString(adcData +  7, 4, ADC_values_raw[1], '0');
        U32_to_HexString(adcData + 11, 4, ADC_values_raw[2], '0');
        U32_to_HexString(adcData + 15, 4, ADC_values_raw[3], '0');
        usbTx(adcData, sizeof(adcData) - 1);
    }


    {
        static uint8_t ctr;
        //LEDR_Set(ctr & 0x01);
        LEDY_Set(ctr & 0x02);
        LEDG_Set(ctr & 0x01);
        if (ctr < 3)
            ctr++;
        else
            ctr = 0;
    }
#if 1
    //UART2_TX_Char(UART2_RX_Char());
    {
        static uint8_t ctr;
    	char buf[10] = "Demo000**\n";
    	buf[4] = toHexDigit(startCtr & 0x0F);
        buf[5] = toHexDigit(ctr & 0x0F);
    	ctr++;
    	buf[6] = '0' + (uart2TxOverrun & 0x07);
        UART2_TX(buf, sizeof(buf));
    }
    {
        char buf[32] = "Rx:x ";
        uint8_t rxData[12];
        uint8_t len = queueRead(&uart2RxQueue, rxData, sizeof(rxData));
        buf[3] = toHexDigit(len);
        if (len > 0)
            memcpy(buf + 5, rxData, len);
        buf[5 + len] = '\n';
        UART2_TX(buf, 5 + len + 1);
    }
#else
    if (UART2_RXNE_Get())
        UART2_TX_Char(UART2_RX_Char());
    else
        UART2_TX_Char('U');
#endif

    displayTask500ms();
}
