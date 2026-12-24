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
#include "sh1106.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BT_NAME           "Akademika_BT"
#define BT_PIN            "1234"
#define BT_RESP_BUF_SIZE  128U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
static char bt_resp[BT_RESP_BUF_SIZE];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
static void PC_Print(const char *msg);
static void Welcome_Screen(void);
static void Title_Screen(void);
static void OLED_Status(const char *title, const char *line1, const char *line2, const char *line3);
static void HC06_Send_AT(const char *cmd, char *resp_buf, size_t buf_size, uint32_t wait_ms);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void PC_Print(const char *msg)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)msg, (uint16_t)strlen(msg), HAL_MAX_DELAY);
}

static void Welcome_Screen(void)
{
  SH1106_Fill(0U);
  SH1106_DrawCenteredText("Welcome to", 5, 1U);
  SH1106_DrawCenteredText("AKADEMIKA", 21, 1U);
  SH1106_DrawCenteredText("LAB SOLUTIONS", 33, 1U);
  SH1106_DrawCenteredText("EMBEDDED IoT KIT", 49, 1U);
  SH1106_Update();
  HAL_Delay(3000U);
}

static void Title_Screen(void)
{
  SH1106_Fill(0U);
  SH1106_DrawCenteredText("BLUETOOTH HC-06", 15, 1U);
  SH1106_DrawCenteredText("AT MODE 115200", 35, 1U);
  SH1106_Update();
  HAL_Delay(3000U);
}

static void OLED_Status(const char *title, const char *line1, const char *line2, const char *line3)
{
  char clipped[17];

  SH1106_Fill(0U);
  snprintf(clipped, sizeof(clipped), "%.16s", title);
  SH1106_DrawText(clipped, 0, 0, 1U);
  SH1106_DrawHLine(0, 12, 128, 1U);

  if (line1 != NULL)
  {
    snprintf(clipped, sizeof(clipped), "%.16s", line1);
    SH1106_DrawText(clipped, 0, 20, 1U);
  }
  if (line2 != NULL)
  {
    snprintf(clipped, sizeof(clipped), "%.16s", line2);
    SH1106_DrawText(clipped, 0, 34, 1U);
  }
  if (line3 != NULL)
  {
    snprintf(clipped, sizeof(clipped), "%.16s", line3);
    SH1106_DrawText(clipped, 0, 48, 1U);
  }

  SH1106_Update();
}

/* HC-06 AT commands do NOT use \r\n */
static void HC06_Send_AT(const char *cmd, char *resp_buf, size_t buf_size, uint32_t wait_ms)
{
  uint8_t dummy = 0U;
  uint8_t ch = 0U;
  size_t len = 0U;

  resp_buf[0] = '\0';

  PC_Print("\r\nTX >> ");
  PC_Print(cmd);
  PC_Print("\r\n");

  /* Flush RX and clear error flags */
  __HAL_UART_CLEAR_FLAG(&huart1, UART_CLEAR_OREF | UART_CLEAR_FEF |
                                 UART_CLEAR_NEF | UART_CLEAR_PEF);
  while (HAL_UART_Receive(&huart1, &dummy, 1U, 2U) == HAL_OK) { }

  /* Transmit raw AT command (no CR/LF for HC-06) */
  HAL_UART_Transmit(&huart1, (uint8_t *)cmd, (uint16_t)strlen(cmd), HAL_MAX_DELAY);

  /* Collect response */
  uint32_t start = HAL_GetTick();
  while ((HAL_GetTick() - start) < wait_ms)
  {
    if (HAL_UART_Receive(&huart1, &ch, 1U, 10U) == HAL_OK)
    {
      if (len + 1U < buf_size)
      {
        resp_buf[len++] = (char)ch;
        resp_buf[len] = '\0';
      }
    }
  }

  PC_Print("RX << ");
  PC_Print((len > 0U) ? resp_buf : "[NO RESPONSE]");
  PC_Print("\r\n");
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
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  SH1106_Init(&hi2c1, true);
  Welcome_Screen();
  Title_Screen();

  PC_Print("\r\n================================\r\n");
  PC_Print(" HC-06 BLUETOOTH AT MODE (115200)\r\n");
  PC_Print("================================\r\n");

  /* STEP 1: AT TEST */
  OLED_Status("HC-06 STEP 1/4", "CMD: AT", "Testing...", NULL);
  HC06_Send_AT("AT", bt_resp, sizeof(bt_resp), 1200U);

  if (strstr(bt_resp, "OK") == NULL)
  {
    OLED_Status("HC-06 ERROR", "No AT Response", "Check Wiring", "or Baud Rate");
    PC_Print("HC-06 not responding at 115200 baud.\r\n");
    while (1) { HAL_Delay(1000U); }
  }
  OLED_Status("HC-06 STEP 1/4", "CMD: AT", "RX:", bt_resp);
  HAL_Delay(1500U);

  /* STEP 2: FIRMWARE VERSION */
  OLED_Status("HC-06 STEP 2/4", "CMD: AT+VERSION", "Reading...", NULL);
  HC06_Send_AT("AT+VERSION", bt_resp, sizeof(bt_resp), 1200U);
  OLED_Status("HC-06 STEP 2/4", "VERSION:", bt_resp, NULL);
  HAL_Delay(1500U);

  /* STEP 3: SET DEVICE NAME */
  {
    char name_cmd[32];
    snprintf(name_cmd, sizeof(name_cmd), "AT+NAME%s", BT_NAME);
    OLED_Status("HC-06 STEP 3/4", "Setting Name:", BT_NAME, NULL);
    HC06_Send_AT(name_cmd, bt_resp, sizeof(bt_resp), 1200U);
    OLED_Status("HC-06 STEP 3/4", "NAME SET:", bt_resp, NULL);
    HAL_Delay(1500U);
  }

  /* STEP 4: SET PAIRING PIN */
  {
    char pin_cmd[24];
    snprintf(pin_cmd, sizeof(pin_cmd), "AT+PIN%s", BT_PIN);
    OLED_Status("HC-06 STEP 4/4", "Setting PIN:", BT_PIN, NULL);
    HC06_Send_AT(pin_cmd, bt_resp, sizeof(bt_resp), 1200U);
    OLED_Status("HC-06 STEP 4/4", "PIN SET:", bt_resp, NULL);
    HAL_Delay(1500U);
  }

  /* READY SCREEN */
  OLED_Status("HC-06 AT READY", "NAME:" BT_NAME, "PIN: " BT_PIN, "BAUD: 115200");
  PC_Print("\r\nHC-06 AT setup complete. Bridge active (send AT cmds without CR/LF):\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    uint8_t byte = 0U;

    /* Forward PC (USART2) -> HC-06 (USART1) */
    if (HAL_UART_Receive(&huart2, &byte, 1U, 2U) == HAL_OK)
    {
      HAL_UART_Transmit(&huart1, &byte, 1U, 10U);
    }

    /* Forward HC-06 (USART1) -> PC (USART2) */
    if (HAL_UART_Receive(&huart1, &byte, 1U, 2U) == HAL_OK)
    {
      HAL_UART_Transmit(&huart2, &byte, 1U, 10U);
    }
  }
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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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
  hi2c1.Init.Timing = 0x00300617;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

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
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart2, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, TRIG_Pin|C4_Pin|C3_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, C2_Pin|C1_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : ECHO_Pin R2_Pin R3_Pin */
  GPIO_InitStruct.Pin = ECHO_Pin|R2_Pin|R3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : TRIG_Pin C4_Pin C3_Pin */
  GPIO_InitStruct.Pin = TRIG_Pin|C4_Pin|C3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : R4_Pin R1_Pin */
  GPIO_InitStruct.Pin = R4_Pin|R1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : C2_Pin C1_Pin */
  GPIO_InitStruct.Pin = C2_Pin|C1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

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
