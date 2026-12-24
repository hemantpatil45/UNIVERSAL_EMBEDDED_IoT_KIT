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
#define AP_SSID           "Akademika_AP"
#define AP_PASS           "12345678"

#define STATUS_LED_PORT   C1_GPIO_Port
#define STATUS_LED_PIN    C1_Pin

#define ESP_RESP_BUF_SIZE 512U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
static char esp_resp[ESP_RESP_BUF_SIZE];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
static void PC_Print(const char *msg);
static void OLED_Display(const char *title, const char *lines[], uint8_t count);
static void OLED_Display_Wrapped(const char *title, const char *message);
static void ESP_Receive_Response(char *resp_buf, size_t buf_size, uint32_t timeout_ms);
static void ESP_Send_Command(const char *cmd, char *resp_buf, size_t buf_size, uint32_t timeout_ms);
static void Show_AP_Ready(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void PC_Print(const char *msg)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)msg, (uint16_t)strlen(msg), HAL_MAX_DELAY);
}

static void OLED_Display(const char *title, const char *lines[], uint8_t count)
{
  char clipped[17];

  SH1106_Fill(0U);

  snprintf(clipped, sizeof(clipped), "%.16s", title);
  SH1106_DrawText(clipped, 0, 0, 1U);
  SH1106_DrawHLine(0, 10, 128, 1U);

  if (lines != NULL)
  {
    uint8_t max_lines = (count > 6U) ? 6U : count;
    for (uint8_t i = 0U; i < max_lines; i++)
    {
      snprintf(clipped, sizeof(clipped), "%.16s", lines[i]);
      SH1106_DrawText(clipped, 0, (int16_t)(14 + (i * 8)), 1U);
    }
  }

  SH1106_Update();
}

static void OLED_Display_Wrapped(const char *title, const char *message)
{
  char line_bufs[6][17];
  const char *line_ptrs[6];
  size_t len = strlen(message);
  uint8_t count = 0U;

  for (size_t pos = 0U; pos < len && count < 6U; pos += 16U)
  {
    snprintf(line_bufs[count], sizeof(line_bufs[count]), "%.16s", &message[pos]);
    line_ptrs[count] = line_bufs[count];
    count++;
  }

  OLED_Display(title, line_ptrs, count);
}

static void ESP_Receive_Response(char *resp_buf, size_t buf_size, uint32_t timeout_ms)
{
  size_t resp_len = 0U;
  uint8_t ch = 0U;
  uint32_t start = HAL_GetTick();

  resp_buf[0] = '\0';

  /* Clear any UART1 error flags before receiving */
  __HAL_UART_CLEAR_FLAG(&huart1, UART_CLEAR_OREF | UART_CLEAR_FEF |
                                 UART_CLEAR_NEF | UART_CLEAR_PEF);

  /* 1. Read all incoming bytes first (no I2C OLED calls inside this loop) */
  while ((HAL_GetTick() - start) < timeout_ms)
  {
    if (HAL_UART_Receive(&huart1, &ch, 1U, 5U) == HAL_OK)
    {
      if (resp_len + 1U < buf_size)
      {
        resp_buf[resp_len++] = (char)ch;
        resp_buf[resp_len] = '\0';
      }

      /* Stop waiting early once ESP-01 finishes responding */
      if (strstr(resp_buf, "OK\r\n") != NULL ||
          strstr(resp_buf, "ERROR\r\n") != NULL ||
          strstr(resp_buf, "FAIL\r\n") != NULL)
      {
        break;
      }
    }
  }

  /* 2. Print response to PC Serial Monitor and OLED */
  if (resp_len > 0U)
  {
    PC_Print(resp_buf);
    OLED_Display_Wrapped("WIFI STATUS", resp_buf);
  }
}

static void ESP_Send_Command(const char *cmd, char *resp_buf, size_t buf_size, uint32_t timeout_ms)
{
  uint8_t dummy = 0U;

  PC_Print("\r\nSTM32 TX >> ");
  PC_Print(cmd);
  PC_Print("\r\n");

  OLED_Display_Wrapped("SENDING AT CMD", cmd);

  /* Clear any leftover UART1 RX bytes and error flags */
  __HAL_UART_CLEAR_FLAG(&huart1, UART_CLEAR_OREF | UART_CLEAR_FEF |
                                 UART_CLEAR_NEF | UART_CLEAR_PEF);
  while (HAL_UART_Receive(&huart1, &dummy, 1U, 2U) == HAL_OK) { }

  /* Transmit AT command + CRLF to ESP-01 on USART1 */
  HAL_UART_Transmit(&huart1, (uint8_t *)cmd, (uint16_t)strlen(cmd), HAL_MAX_DELAY);
  HAL_UART_Transmit(&huart1, (uint8_t *)"\r\n", 2U, HAL_MAX_DELAY);

  PC_Print("ESP-01 RX <<\r\n");
  ESP_Receive_Response(resp_buf, buf_size, timeout_ms);

  if (strstr(resp_buf, "OK") != NULL)
  {
    PC_Print("\r\n[SUCCESS]\r\n");
  }
  else if (resp_buf[0] != '\0')
  {
    PC_Print("\r\n[RESPONSE RECEIVED]\r\n");
  }
  else
  {
    PC_Print("\r\n[NO RESPONSE]\r\n");
  }
}

static void Show_AP_Ready(void)
{
  const char *ready_lines[] = {
    AP_SSID,
    "192.168.4.1",
    "Password:",
    AP_PASS,
    "LED: ON"
  };
  OLED_Display("WIFI AP READY", ready_lines, 5U);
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
  HAL_GPIO_WritePin(STATUS_LED_PORT, STATUS_LED_PIN, GPIO_PIN_RESET);
  SH1106_Init(&hi2c1, true);

  PC_Print("\r\n================================\r\n");
  PC_Print(" AKADEMIKA LAB SOLUTIONS\r\n");
  PC_Print(" STM32 ESP-01 WIFI AP\r\n");
  PC_Print("================================\r\n");

  {
    const char *init_lines[] = { "ESP-01 MODULE", "UART1: 115200", "Please wait..." };
    OLED_Display("WIFI INIT", init_lines, 3U);
    HAL_Delay(2000U);
  }

  /* STEP 1: AT TEST */
  {
    const char *s1[] = { "Testing ESP-01" };
    OLED_Display("STEP 1/5", s1, 1U);
    ESP_Send_Command("AT", esp_resp, sizeof(esp_resp), 2000U);

    if (strstr(esp_resp, "OK") == NULL)
    {
      const char *err[] = { "No AT response", "Check wiring" };
      OLED_Display("ESP ERROR", err, 2U);
      PC_Print("ESP communication failed.\r\n");
      while (1) { HAL_Delay(1000U); }
    }
    HAL_Delay(1000U);
  }

  /* STEP 2: AP MODE */
  {
    const char *s2[] = { "Setting AP mode" };
    OLED_Display("STEP 2/5", s2, 1U);
    ESP_Send_Command("AT+CWMODE=2", esp_resp, sizeof(esp_resp), 3000U);
    HAL_Delay(1000U);
  }

  /* STEP 3: ACCESS POINT */
  {
    const char *s3[] = { "Setting SSID" };
    char ap_cmd[64];
    OLED_Display("STEP 3/5", s3, 1U);
    snprintf(ap_cmd, sizeof(ap_cmd), "AT+CWSAP=\"%s\",\"%s\",5,4", AP_SSID, AP_PASS);
    ESP_Send_Command(ap_cmd, esp_resp, sizeof(esp_resp), 5000U);
    HAL_Delay(1000U);
  }

  /* STEP 4: MULTIPLE CONNECTIONS */
  {
    const char *s4[] = { "Multiple clients" };
    OLED_Display("STEP 4/5", s4, 1U);
    ESP_Send_Command("AT+CIPMUX=1", esp_resp, sizeof(esp_resp), 3000U);
    HAL_Delay(1000U);
  }

  /* STEP 5: IP ADDRESS */
  {
    const char *s5[] = { "Getting IP" };
    OLED_Display("STEP 5/5", s5, 1U);
    ESP_Send_Command("AT+CIFSR", esp_resp, sizeof(esp_resp), 3000U);
  }

  /* WIFI READY */
  HAL_GPIO_WritePin(STATUS_LED_PORT, STATUS_LED_PIN, GPIO_PIN_SET);
  Show_AP_Ready();

  PC_Print("\r\n================================\r\n");
  PC_Print(" WIFI ACCESS POINT READY\r\n");
  PC_Print("================================\r\n");
  PC_Print("SSID     : " AP_SSID "\r\n");
  PC_Print("PASSWORD : " AP_PASS "\r\n");
  PC_Print("IP       : 192.168.4.1\r\n");
  PC_Print("================================\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    HAL_Delay(1000U);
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
