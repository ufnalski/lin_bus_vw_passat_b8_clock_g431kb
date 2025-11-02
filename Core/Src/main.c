/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "i2c.h"
#include "rtc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ssd1306.h"
#include "rtc_conf.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define LIN_SEND_PERIOD 150
#define GROUNDHOG_DAY_LENGTH (4*60*1000)  // 4 minutes
#define TX_BUFFER_SIZE 11
#define VW_B8_CLOCK_MSG_ID 0x33  // diagnostics at 0x35 - not implemented here
#define VW_B8_CLOCK_PAYLOAD_SIZE 8
#define HOURS_BIT_SHIFT 14  // guessing and checking
#define MINUTES_BIT_SHIFT 19  // guessing and checking
#define BACKLIGHT_ON_OFF 1
#define REPEAT_SET_COMMAND 10  // seems to be necessary for the Audi version

//#define GROUNDHOG_DAY

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

COM_InitTypeDef BspCOMInit;

/* USER CODE BEGIN PV */

uint8_t txData[TX_BUFFER_SIZE];

union
{
	uint32_t word;
	uint8_t byte[4];
} word2byte;

uint32_t LinSendSoftTimer;
uint32_t GroundhogSoftTimer;
uint8_t backlight_intensity;
uint8_t set_time_flag;

extern RTC_TimeTypeDef timeNow;
extern RTC_DateTypeDef dateNow;

char lcd_line[32];

uint8_t repeat_counter = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

// https://controllerstech.com/stm32-uart-8-lin-protocol-part-1/
uint8_t Pid_Calc(uint8_t ID);
uint8_t Checksum_Calc(uint8_t PID, uint8_t *data, uint8_t size);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{

	/* USER CODE BEGIN 1 */

	/* USER CODE END 1 */

	/* MCU Configuration--------------------------------------------------------*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* USER CODE BEGIN Init */

	/* USER CODE END Init */

	/* Configure the system clock */
	SystemClock_Config();

	/* USER CODE BEGIN SysInit */

	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_DMA_Init();
	MX_USART1_UART_Init();
	MX_TIM2_Init();
	MX_I2C3_Init();
	MX_RTC_Init();
	/* USER CODE BEGIN 2 */

	SetRtcCompilationTimeAndDate();

	HAL_TIM_Encoder_Start_IT(&htim2, TIM_CHANNEL_ALL);
	__HAL_TIM_SET_COUNTER(&htim2, (4 * 200));

	ssd1306_Init();
	ssd1306_Fill(Black);
	ssd1306_SetCursor(20, 2);
	ssd1306_WriteString("ufnalski.edu.pl", Font_6x8, White);
	ssd1306_SetCursor(30, 16);
	ssd1306_WriteString("VW Passat B8", Font_6x8, White);
	ssd1306_SetCursor(35, 28);
	ssd1306_WriteString("\"LIN&Clock\"", Font_6x8, White);
	ssd1306_UpdateScreen();

	LinSendSoftTimer = HAL_GetTick();
	GroundhogSoftTimer = HAL_GetTick();

	/* USER CODE END 2 */

	/* Initialize COM1 port (115200, 8 bits (7-bit data + 1 stop bit), no parity */
	BspCOMInit.BaudRate = 115200;
	BspCOMInit.WordLength = COM_WORDLENGTH_8B;
	BspCOMInit.StopBits = COM_STOPBITS_1;
	BspCOMInit.Parity = COM_PARITY_NONE;
	BspCOMInit.HwFlowCtl = COM_HWCONTROL_NONE;
	if (BSP_COM_Init(COM1, &BspCOMInit) != BSP_ERROR_NONE)
	{
		Error_Handler();
	}

	/* USER CODE BEGIN BSP */

	/* -- Sample board code to send message over COM1 port ---- */
	printf("\r\nWelcome to LIN bus world!\n\r");

	/* USER CODE END BSP */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{

#ifdef GROUNDHOG_DAY
		if (HAL_GetTick() - GroundhogSoftTimer > GROUNDHOG_DAY_LENGTH)
		{
			GroundhogSoftTimer = HAL_GetTick();
			GetCompilationTime(&timeNow);
			HAL_RTC_SetTime(&hrtc, &timeNow, RTC_FORMAT_BIN);
			set_time_flag = 1;
		}
#endif

		if (HAL_GetTick() - LinSendSoftTimer > LIN_SEND_PERIOD)
		{
			LinSendSoftTimer = HAL_GetTick();

			backlight_intensity = (__HAL_TIM_GET_COUNTER(&htim2) / 4) & 0xFF;

			txData[0] = 0x55;
			txData[1] = Pid_Calc(VW_B8_CLOCK_MSG_ID);

			if (set_time_flag == 1)
			{
				HAL_RTC_GetTime(&hrtc, &timeNow, RTC_FORMAT_BIN);
				HAL_RTC_GetDate(&hrtc, &dateNow, RTC_FORMAT_BIN);
				__HAL_TIM_SET_COUNTER(&htim2, (4 * 0xFE));
				word2byte.word = 0;
				word2byte.word = (backlight_intensity) /* | (0 << 8) *//* backlight off */
				| (timeNow.Hours << HOURS_BIT_SHIFT)
						| (timeNow.Minutes << MINUTES_BIT_SHIFT);

				repeat_counter++;
				if (repeat_counter > REPEAT_SET_COMMAND - 1)
				{
					set_time_flag = 0;
					repeat_counter = 0;
				}
			}
			else
			{
				// keep backlight without resetting time
				// This can be probably achieved by setting a specific bit - find which one :)
				// Nevertheless, sending a non-existent time does the job too.
				word2byte.word = (backlight_intensity) | (BACKLIGHT_ON_OFF << 8)
						| (25 << HOURS_BIT_SHIFT) | (60 << MINUTES_BIT_SHIFT);
			}

			txData[2] = word2byte.byte[0];
			txData[3] = word2byte.byte[1];
			txData[4] = word2byte.byte[2];
			txData[5] = word2byte.byte[3];

			txData[2 + VW_B8_CLOCK_PAYLOAD_SIZE] = Checksum_Calc(txData[1],
					txData + 2, VW_B8_CLOCK_PAYLOAD_SIZE); // enhanced checksum

			HAL_LIN_SendBreak(&huart1);
			HAL_UART_Transmit(&huart1, txData, 2 + VW_B8_CLOCK_PAYLOAD_SIZE + 1,
			LIN_SEND_PERIOD);

			HAL_GPIO_TogglePin(BLUE_LED_GPIO_Port, BLUE_LED_Pin);

			HAL_RTC_GetTime(&hrtc, &timeNow, RTC_FORMAT_BIN);
			HAL_RTC_GetDate(&hrtc, &dateNow, RTC_FORMAT_BIN);
			sprintf(lcd_line, "%02d:%02d:%02d", timeNow.Hours, timeNow.Minutes,
					timeNow.Seconds);
			ssd1306_SetCursor(42, 40);
			ssd1306_WriteString(lcd_line, Font_6x8, White);
			sprintf(lcd_line, "Backlight: %d  ", backlight_intensity);
			ssd1306_SetCursor(2, 56);
			ssd1306_WriteString(lcd_line, Font_6x8, White);
			ssd1306_UpdateScreen();
		}
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void)
{
	RCC_OscInitTypeDef RCC_OscInitStruct =
	{ 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct =
	{ 0 };

	/** Configure the main internal regulator output voltage
	 */
	HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI
			| RCC_OSCILLATORTYPE_LSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.LSIState = RCC_LSI_ON;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
	RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
	RCC_OscInitStruct.PLL.PLLN = 85;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
	RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
	RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
	{
		Error_Handler();
	}
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if (GPIO_Pin == ENCODER_BUTTON_Pin)
	{
		set_time_flag = 1;
	}
}

uint8_t Pid_Calc(uint8_t ID)
{
	if (ID > 0x3F)
		Error_Handler();
	uint8_t IDBuf[6];
	for (int i = 0; i < 6; i++)
	{
		IDBuf[i] = (ID >> i) & 0x01;
	}

	uint8_t P0 = (IDBuf[0] ^ IDBuf[1] ^ IDBuf[2] ^ IDBuf[4]) & 0x01;
	uint8_t P1 = ~((IDBuf[1] ^ IDBuf[3] ^ IDBuf[4] ^ IDBuf[5]) & 0x01);

	ID = ID | (P0 << 6) | (P1 << 7);
	return ID;
}

uint8_t Checksum_Calc(uint8_t PID, uint8_t *data, uint8_t size)
{
	uint8_t buffer[size + 2];
	uint16_t sum = 0;
	buffer[0] = PID;
	for (int i = 0; i < size; i++)
	{
		buffer[i + 1] = data[i];
	}

	for (int i = 0; i < size + 1; i++)
	{
		sum = sum + buffer[i];
		if (sum > 0xff)
			sum = sum - 0xff;
	}

	sum = 0xff - sum;
	return sum;
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/**
 * @}
 */

/**
 * @}
 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void)
{
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1)
	{
	}
	/* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
