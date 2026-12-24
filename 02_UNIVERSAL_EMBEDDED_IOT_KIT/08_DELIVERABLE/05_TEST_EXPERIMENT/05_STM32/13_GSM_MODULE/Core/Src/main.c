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
#include <stdbool.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct {
  const char *text;
  int16_t y;
} OledLine_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define MOBILE_NUMBER      "+917410747983"
#define GSM_RESP_BUF_SIZE  256U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
static char gsm_resp[GSM_RESP_BUF_SIZE];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
static void PC_Print(const char *msg);
static void Show_Screen(const OledLine_t *lines, uint8_t count);
static void Welcome_Screen(void);
static void Title_Screen(void);
static void GSM_Clear_UART(void);
static void GSM_Read_Response(char *resp_buf, size_t buf_size, uint32_t wait_ms, bool stop_on_ok);
static void GSM_Send_AT(const char *cmd, char *resp_buf, size_t buf_size, uint32_t wait_ms);
static bool GSM_Is_Registered(const char *resp, const char *prefix);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void PC_Print(const char *msg)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)msg, (uint16_t)strlen(msg), HAL_MAX_DELAY);
}

static void Show_Screen(const OledLine_t *lines, uint8_t count)
{
  SH1106_Fill(0U);
  for (uint8_t i = 0U; i < count; i++)
  {
    SH1106_DrawText(lines[i].text, 0, lines[i].y, 1U);
  }
  SH1106_Update();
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
  SH1106_DrawCenteredText("GSM EXPERIMENT", 15, 1U);
  SH1106_DrawCenteredText("VOICE CALLING", 35, 1U);
  SH1106_Update();
  HAL_Delay(3000U);
}

static void GSM_Clear_UART(void)
{
  uint8_t dummy = 0U;
  __HAL_UART_CLEAR_FLAG(&huart1, UART_CLEAR_OREF | UART_CLEAR_FEF |
                                 UART_CLEAR_NEF | UART_CLEAR_PEF);
  while (HAL_UART_Receive(&huart1, &dummy, 1U, 2U) == HAL_OK) { }
}

static void GSM_Read_Response(char *resp_buf, size_t buf_size, uint32_t wait_ms, bool stop_on_ok)
{
  size_t len = 0U;
  uint8_t ch = 0U;
  uint32_t start = HAL_GetTick();

  resp_buf[0] = '\0';
  __HAL_UART_CLEAR_FLAG(&huart1, UART_CLEAR_OREF | UART_CLEAR_FEF |
                                 UART_CLEAR_NEF | UART_CLEAR_PEF);

  while ((HAL_GetTick() - start) < wait_ms)
  {
    if (HAL_UART_Receive(&huart1, &ch, 1U, 5U) == HAL_OK)
    {
      if (len + 1U < buf_size)
      {
        resp_buf[len++] = (char)ch;
        resp_buf[len] = '\0';
      }

      if (stop_on_ok &&
          (strstr(resp_buf, "OK\r\n") != NULL ||
           strstr(resp_buf, "ERROR\r\n") != NULL))
      {
        break;
      }
    }
  }
}

static void GSM_Send_AT(const char *cmd, char *resp_buf, size_t buf_size, uint32_t wait_ms)
{
  PC_Print("\r\n>> ");
  PC_Print(cmd);
  PC_Print("\r\n");

  GSM_Clear_UART();

  HAL_UART_Transmit(&huart1, (uint8_t *)cmd, (uint16_t)strlen(cmd), HAL_MAX_DELAY);
  HAL_UART_Transmit(&huart1, (uint8_t *)"\r\n", 2U, HAL_MAX_DELAY);

  GSM_Read_Response(resp_buf, buf_size, wait_ms, true);

  PC_Print("<< ");
  PC_Print(resp_buf);
  PC_Print("\r\n");
}

static bool GSM_Is_Registered(const char *resp, const char *prefix)
{
  char pat[24];
  const char *modes[] = { "0,1", "0,5", "1,1", "1,5" };

  for (uint8_t i = 0U; i < 4U; i++)
  {
    snprintf(pat, sizeof(pat), "%s: %s", prefix, modes[i]);
    if (strstr(resp, pat) != NULL)
    {
      return true;
    }
  }
  return false;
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

  /* STEP 1: INITIALIZATION */
  {
    const OledLine_t s1[] = {
      { "GSM INITIALIZING", 5 },
      { "Please wait...",   25 }
    };
    Show_Screen(s1, 2U);
    HAL_Delay(2000U);
    GSM_Clear_UART();
  }

  /* STEP 2: CHECK MODEM */
  GSM_Send_AT("AT", gsm_resp, sizeof(gsm_resp), 2000U);
  if (strstr(gsm_resp, "OK") == NULL)
  {
    const OledLine_t err[] = {
      { "GSM ERROR",      5 },
      { "No AT response", 25 }
    };
    Show_Screen(err, 2U);
    PC_Print("ERROR: Modem not responding\r\n");
    while (1) { HAL_Delay(1000U); }
  }

  /* STEP 3: DISABLE ECHO */
  GSM_Send_AT("ATE0", gsm_resp, sizeof(gsm_resp), 1000U);

  /* STEP 4: SIM STATUS */
  GSM_Send_AT("AT+CPIN?", gsm_resp, sizeof(gsm_resp), 2000U);
  if (strstr(gsm_resp, "READY") == NULL)
  {
    const OledLine_t err[] = {
      { "SIM NOT READY",  5 },
      { "Check SIM card", 25 }
    };
    Show_Screen(err, 2U);
    PC_Print("ERROR: SIM not ready\r\n");
    while (1) { HAL_Delay(1000U); }
  }

  /* STEP 5: SIGNAL STRENGTH */
  GSM_Send_AT("AT+CSQ", gsm_resp, sizeof(gsm_resp), 1500U);

  /* STEP 6: NETWORK REGISTRATION */
  GSM_Send_AT("AT+CEREG?", gsm_resp, sizeof(gsm_resp), 2000U);
  bool registered = GSM_Is_Registered(gsm_resp, "+CEREG");

  if (!registered)
  {
    GSM_Send_AT("AT+CREG?", gsm_resp, sizeof(gsm_resp), 1500U);
    registered = GSM_Is_Registered(gsm_resp, "+CREG");
  }

  if (!registered)
  {
    const OledLine_t err[] = {
      { "NETWORK ERROR",  5 },
      { "Not registered", 25 }
    };
    Show_Screen(err, 2U);
    PC_Print("ERROR: Network not registered\r\n");
    while (1) { HAL_Delay(1000U); }
  }

  /* STEP 7: DIAL NUMBER */
  {
    const char *num = MOBILE_NUMBER;
    size_t num_len = strlen(num);
    const char *display_num = (num_len > 13U) ? &num[num_len - 13U] : num;
    char dial_cmd[32];

    const OledLine_t dial_scr[] = {
      { "NETWORK READY", 0  },
      { "CALLING...",    18 },
      { display_num,     35 },
      { "Please wait",   51 }
    };
    Show_Screen(dial_scr, 4U);

    PC_Print("\r\nCALLING: " MOBILE_NUMBER "\r\n");
    GSM_Clear_UART();

    snprintf(dial_cmd, sizeof(dial_cmd), "ATD%s;\r\n", MOBILE_NUMBER);
    HAL_UART_Transmit(&huart1, (uint8_t *)dial_cmd, (uint16_t)strlen(dial_cmd), HAL_MAX_DELAY);
  }

  /* STEP 8: MONITOR CALL */
  {
    const OledLine_t init_scr[] = {
      { "CALL INITIATED", 5  },
      { "Waiting for",    25 },
      { "call status...", 40 }
    };
    Show_Screen(init_scr, 3U);
  }

  bool call_active = true;
  while (call_active)
  {
    GSM_Read_Response(gsm_resp, sizeof(gsm_resp), 1000U, false);

    if (gsm_resp[0] != '\0')
    {
      PC_Print("GSM: ");
      PC_Print(gsm_resp);
      PC_Print("\r\n");

      if (strstr(gsm_resp, "NO CARRIER") != NULL)
      {
        const OledLine_t scr[] = {
          { "CALL ENDED",   10 },
          { "Disconnected", 30 }
        };
        Show_Screen(scr, 2U);
        call_active = false;
      }
      else if (strstr(gsm_resp, "BUSY") != NULL)
      {
        const OledLine_t scr[] = {
          { "LINE BUSY",     15 },
          { "Call rejected", 35 }
        };
        Show_Screen(scr, 2U);
        call_active = false;
      }
      else if (strstr(gsm_resp, "NO ANSWER") != NULL)
      {
        const OledLine_t scr[] = {
          { "NO ANSWER",    15 },
          { "Call timeout", 35 }
        };
        Show_Screen(scr, 2U);
        call_active = false;
      }
      else if (strstr(gsm_resp, "CONNECT") != NULL)
      {
        const OledLine_t scr[] = {
          { "CALL CONNECTED", 10 },
          { "Voice active",   30 }
        };
        Show_Screen(scr, 2U);
      }
    }
  }

  PC_Print("GSM experiment stopped\r\n");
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
