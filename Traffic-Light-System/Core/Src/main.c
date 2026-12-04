
/* USER CODE BEGIN Header */

/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "scheduler.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "dht20.h"
#include "lcd.h"
#include "global.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LCD_I2C_ADDRESS        0x21

#define TL_SIGNAL_TEST         0

#define SENSOR_START_DELAY     100
#define SENSOR_PERIOD_TICKS    200
#define SENSOR_WAIT_TICKS      8
#define SENSOR_RETRY_TICKS     3
#define SENSOR_MAX_RETRY       3

#define DISPLAY_START_DELAY    10
#define DISPLAY_PERIOD_TICKS   20
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
static uint8_t dht20_ready = 0;
static uint8_t lcd_ready = 0;

static int sensor_temperature_x10 = 0;
static int sensor_humidity_x10 = 0;
static uint8_t sensor_valid = 0;
static uint8_t sensor_retry = 0;

static char shown_line2[40] = "";

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM2_Init(void);

/* USER CODE BEGIN PFP */
static void sensor_start_task(void);
static void sensor_read_task(void);
static void display_task(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static void sensor_read_task(void)
{
    float temperature;
    float humidity;

    HAL_StatusTypeDef result = DHT20_Fetch(&temperature, &humidity);

    if (result == HAL_OK)
    {
        sensor_temperature_x10 =
            (int)(temperature * 10.0f +
            ((temperature >= 0.0f) ? 0.5f : -0.5f));

        sensor_humidity_x10 =
            (int)(humidity * 10.0f + 0.5f);

        sensor_valid = 1;
    }
    else if (result == HAL_BUSY && sensor_retry < SENSOR_MAX_RETRY)
    {
        sensor_retry++;

        if (SCH_Add_Task(sensor_read_task, SENSOR_RETRY_TICKS, 0) == NO_TASK_ID)
        {
            sensor_valid = 0;
        }
    }
    else
    {
        sensor_valid = 0;
    }
}

static void sensor_start_task(void)
{
    if (!dht20_ready)
    {
        return;
    }

    sensor_retry = 0;

    if (DHT20_Trigger() == HAL_OK)
    {
        if (SCH_Add_Task(sensor_read_task, SENSOR_WAIT_TICKS, 0) == NO_TASK_ID)
        {
            sensor_valid = 0;
        }
    }
    else
    {
        sensor_valid = 0;
    }
}

static void display_task(void)
{
    char line2[40];

    if (!lcd_ready)
    {
        return;
    }

    if (status >= TUNE_INIT)
    {
        shown_line2[0] = '\0';
        return;
    }

    if (sensor_valid)
    {
        int t = sensor_temperature_x10;
        int h = sensor_humidity_x10;
        int abs_t = (t < 0) ? -t : t;

        snprintf(line2, sizeof(line2), "T:%s%d.%dC H:%d.%d%%",
                 (t < 0) ? "-" : "",
                 abs_t / 10,
                 abs_t % 10,
                 h / 10,
                 h % 10);
    }
    else
    {
        snprintf(line2, sizeof(line2), "T:--.-C H:--.-%%");
    }

    if (strcmp(line2, shown_line2) != 0)
    {
        LCD_PrintLine(1, line2);
        strcpy(shown_line2, line2);
    }
}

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
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();

  /* USER CODE BEGIN 2 */

  __HAL_AFIO_REMAP_SWJ_NOJTAG();

  traffic_set_both(TL_RED, TL_RED);

  if (DHT20_Init(&hi2c1) == HAL_OK)
  {
      dht20_ready = 1;
  }

  if (LCD_Init(&hi2c1, LCD_I2C_ADDRESS) == HAL_OK)
  {
      lcd_ready = 1;

      LCD_Clear();
      LCD_PrintLine(0, "CO3009 SYSTEM");
      LCD_PrintLine(1, "Starting...");
  }

#if TL_SIGNAL_TEST
  while (1)
  {
      char line2[24];

      // TEST 1: Encoded combinations for Road 1
      for (uint8_t i = 0; i < 4; i++)
      {
          uint8_t a = (i >> 1) & 1;
          uint8_t b = i & 1;

          HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, GPIO_PIN_RESET);
          HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, GPIO_PIN_RESET);

          HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin,
                            a ? GPIO_PIN_SET : GPIO_PIN_RESET);
          HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin,
                            b ? GPIO_PIN_SET : GPIO_PIN_RESET);

          snprintf(line2, sizeof(line2), "A=%u B=%u", a, b);

          if (lcd_ready)
          {
              LCD_PrintLine(0, "ROAD 1 ENCODE");
              LCD_PrintLine(1, line2);
          }

          HAL_Delay(2000);
      }

      // TEST 2: Encoded combinations for Road 2
      for (uint8_t i = 0; i < 4; i++)
      {
          uint8_t a = (i >> 1) & 1;
          uint8_t b = i & 1;

          HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, GPIO_PIN_RESET);
          HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, GPIO_PIN_RESET);

          HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin,
                            a ? GPIO_PIN_SET : GPIO_PIN_RESET);
          HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin,
                            b ? GPIO_PIN_SET : GPIO_PIN_RESET);

          snprintf(line2, sizeof(line2), "A=%u B=%u", a, b);

          if (lcd_ready)
          {
              LCD_PrintLine(0, "ROAD 2 ENCODE");
              LCD_PrintLine(1, line2);
          }

          HAL_Delay(2000);
      }

      // TEST 3: Individual GPIO pin test
      HAL_GPIO_WritePin(GPIOB,
                        TL1_A_Pin | TL1_B_Pin | TL2_A_Pin | TL2_B_Pin,
                        GPIO_PIN_RESET);

      HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, GPIO_PIN_SET);
      if (lcd_ready) LCD_PrintLine(0, "PIN TL1_A TEST");
      HAL_Delay(2000);
      HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, GPIO_PIN_RESET);
      HAL_Delay(1000);

      HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, GPIO_PIN_SET);
      if (lcd_ready) LCD_PrintLine(0, "PIN TL1_B TEST");
      HAL_Delay(2000);
      HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, GPIO_PIN_RESET);
      HAL_Delay(1000);

      HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, GPIO_PIN_SET);
      if (lcd_ready) LCD_PrintLine(0, "PIN TL2_A TEST");
      HAL_Delay(2000);
      HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, GPIO_PIN_RESET);
      HAL_Delay(1000);

      HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, GPIO_PIN_SET);
      if (lcd_ready) LCD_PrintLine(0, "PIN TL2_B TEST");
      HAL_Delay(2000);
      HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, GPIO_PIN_RESET);
      HAL_Delay(1000);
  }
#endif

  SCH_Init();

  if (SCH_Add_Task(timerRun, 1, 1) == NO_TASK_ID)
  {
      Error_Handler();
  }

  if (SCH_Add_Task(button_reading, 1, 1) == NO_TASK_ID)
  {
      Error_Handler();
  }

  if (SCH_Add_Task(fsm_automatic_run, 1, 1) == NO_TASK_ID)
  {
      Error_Handler();
  }

  if (SCH_Add_Task(fsm_manual_run, 1, 1) == NO_TASK_ID)
  {
      Error_Handler();
  }

  if (SCH_Add_Task(fsm_tuning_run, 1, 1) == NO_TASK_ID)
  {
      Error_Handler();
  }

  if (SCH_Add_Task(sensor_start_task,
                   SENSOR_START_DELAY,
                   SENSOR_PERIOD_TICKS) == NO_TASK_ID)
  {
      Error_Handler();
  }

  if (SCH_Add_Task(display_task,
                   DISPLAY_START_DELAY,
                   DISPLAY_PERIOD_TICKS) == NO_TASK_ID)
  {
      Error_Handler();
  }

  if (HAL_TIM_Base_Start_IT(&htim2) != HAL_OK)
  {
      Error_Handler();
  }

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1)
  {
	    SCH_Dispatch_Tasks();
  }

  /* USER CODE END WHILE */

  /* USER CODE BEGIN 3 */

  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;

  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 6399;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 99;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }

  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;

  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }

  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;

  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;

  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN USART2_UART_Init 2 */

  /* USER CODE END USART2_UART_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, TL2_B_Pin|TL1_A_Pin|TL2_A_Pin|TL1_B_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : TL2_B_Pin TL1_A_Pin TL2_A_Pin TL1_B_Pin */
  GPIO_InitStruct.Pin = TL2_B_Pin|TL1_A_Pin|TL2_A_Pin|TL1_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : BTN2_A_Pin */
  GPIO_InitStruct.Pin = BTN2_A_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BTN2_A_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : BTN1_A_Pin BTN1_B_Pin */
  GPIO_InitStruct.Pin = BTN1_A_Pin|BTN1_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : BTN2_B_Pin */
  GPIO_InitStruct.Pin = BTN2_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BTN2_B_GPIO_Port, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        SCH_Update();
    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval int
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add your own implementation to report the HAL error return state */
  __disable_irq();

  while (1)
  {
  }

  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number.
  * @param  file: pointer to the source file
  * @param  line: assert_param error line number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and the source line number */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
