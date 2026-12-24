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

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LORA_CS_PORT         GPIOC
#define LORA_CS_PIN          GPIO_PIN_10
#define LORA_RST_PORT        GPIOC
#define LORA_RST_PIN         GPIO_PIN_11   /* Optional: connect to LoRa RST */

#define LORA_FREQ_HZ         433000000UL   /* 433 MHz (RA-02 / SX1278) */

/* SX127x Register Map */
#define REG_FIFO             0x00U
#define REG_OP_MODE          0x01U
#define REG_FRF_MSB          0x06U
#define REG_FRF_MID          0x07U
#define REG_FRF_LSB          0x08U
#define REG_PA_CONFIG        0x09U
#define REG_FIFO_ADDR_PTR    0x0DU
#define REG_FIFO_TX_BASE     0x0EU
#define REG_FIFO_RX_BASE     0x0FU
#define REG_IRQ_FLAGS        0x12U
#define REG_MODEM_CONFIG_1   0x1DU
#define REG_MODEM_CONFIG_2   0x1EU
#define REG_PREAMBLE_MSB     0x20U
#define REG_PREAMBLE_LSB     0x21U
#define REG_PAYLOAD_LENGTH   0x22U
#define REG_SYNC_WORD        0x39U
#define REG_VERSION          0x42U

/* Operating Modes */
#define MODE_LONG_RANGE      0x80U
#define MODE_SLEEP           0x00U
#define MODE_STDBY           0x01U
#define MODE_TX              0x03U
#define IRQ_TX_DONE_MASK     0x08U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
static uint32_t packet_count = 0U;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */
static void UART_Print(const char *msg);
static void Welcome_Screen(void);
static void Title_Screen(void);
static uint8_t LoRa_ReadReg(uint8_t addr);
static void LoRa_WriteReg(uint8_t addr, uint8_t val);
static bool LoRa_Init(uint32_t freq_hz);
static bool LoRa_Transmit(const uint8_t *data, uint8_t len, uint32_t timeout_ms);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void UART_Print(const char *msg)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)msg, (uint16_t)strlen(msg), HAL_MAX_DELAY);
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
  SH1106_DrawCenteredText("LORA EXPERIMENT", 15, 1U);
  SH1106_DrawCenteredText("SX1278 TX MODE", 35, 1U);
  SH1106_Update();
  HAL_Delay(3000U);
}

/* ============================================================================
 * SX1278 / SX1276 LORA DRIVER (SPI1 + PC11 CS)
 * ============================================================================ */
static uint8_t LoRa_ReadReg(uint8_t addr)
{
  uint8_t tx[2] = { (uint8_t)(addr & 0x7FU), 0x00U };
  uint8_t rx[2] = { 0U, 0U };

  HAL_GPIO_WritePin(LORA_CS_PORT, LORA_CS_PIN, GPIO_PIN_RESET);
  HAL_SPI_TransmitReceive(&hspi1, tx, rx, 2U, 100U);
  HAL_GPIO_WritePin(LORA_CS_PORT, LORA_CS_PIN, GPIO_PIN_SET);

  return rx[1];
}

static void LoRa_WriteReg(uint8_t addr, uint8_t val)
{
  uint8_t tx[2] = { (uint8_t)(addr | 0x80U), val };

  HAL_GPIO_WritePin(LORA_CS_PORT, LORA_CS_PIN, GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi1, tx, 2U, 100U);
  HAL_GPIO_WritePin(LORA_CS_PORT, LORA_CS_PIN, GPIO_PIN_SET);
}

static bool LoRa_Init(uint32_t freq_hz)
{
  /* Hardware reset pulse on PC10 (if connected) */
  HAL_GPIO_WritePin(LORA_CS_PORT, LORA_CS_PIN, GPIO_PIN_SET);
  HAL_GPIO_WritePin(LORA_RST_PORT, LORA_RST_PIN, GPIO_PIN_RESET);
  HAL_Delay(10U);
  HAL_GPIO_WritePin(LORA_RST_PORT, LORA_RST_PIN, GPIO_PIN_SET);
  HAL_Delay(20U);

  /* Verify SX127x silicon version (must be 0x12) */
  uint8_t ver = LoRa_ReadReg(REG_VERSION);
  if (ver != 0x12U)
  {
    return false;
  }

  /* Put in Sleep + LoRa mode */
  LoRa_WriteReg(REG_OP_MODE, MODE_LONG_RANGE | MODE_SLEEP);
  HAL_Delay(10U);

  /* Set Carrier Frequency: Frf = (freq_hz << 19) / 32000000 */
  uint64_t frf = ((uint64_t)freq_hz << 19) / 32000000ULL;
  LoRa_WriteReg(REG_FRF_MSB, (uint8_t)(frf >> 16));
  LoRa_WriteReg(REG_FRF_MID, (uint8_t)(frf >> 8));
  LoRa_WriteReg(REG_FRF_LSB, (uint8_t)(frf >> 0));

  /* FIFO base addresses */
  LoRa_WriteReg(REG_FIFO_TX_BASE, 0x00U);
  LoRa_WriteReg(REG_FIFO_RX_BASE, 0x00U);

  /* Modem config: BW = 125 kHz, CR = 4/5, Explicit Header, SF = 7, CRC ON */
  LoRa_WriteReg(REG_MODEM_CONFIG_1, 0x72U);
  LoRa_WriteReg(REG_MODEM_CONFIG_2, 0x74U);

  /* Preamble = 8 symbols, Sync Word = 0x12 (private network) */
  LoRa_WriteReg(REG_PREAMBLE_MSB, 0x00U);
  LoRa_WriteReg(REG_PREAMBLE_LSB, 0x08U);
  LoRa_WriteReg(REG_SYNC_WORD, 0x12U);

  /* TX Power: PA_BOOST, +17 dBm */
  LoRa_WriteReg(REG_PA_CONFIG, 0x8FU);

  /* Enter Standby mode */
  LoRa_WriteReg(REG_OP_MODE, MODE_LONG_RANGE | MODE_STDBY);
  return true;
}

static bool LoRa_Transmit(const uint8_t *data, uint8_t len, uint32_t timeout_ms)
{
  /* Standby mode and reset FIFO pointer */
  LoRa_WriteReg(REG_OP_MODE, MODE_LONG_RANGE | MODE_STDBY);
  LoRa_WriteReg(REG_FIFO_ADDR_PTR, 0x00U);
  LoRa_WriteReg(REG_PAYLOAD_LENGTH, len);

  /* Write payload bytes into FIFO */
  for (uint8_t i = 0U; i < len; i++)
  {
    LoRa_WriteReg(REG_FIFO, data[i]);
  }

  /* Clear IRQ flags and start TX */
  LoRa_WriteReg(REG_IRQ_FLAGS, 0xFFU);
  LoRa_WriteReg(REG_OP_MODE, MODE_LONG_RANGE | MODE_TX);

  /* Wait for TxDone flag */
  uint32_t start = HAL_GetTick();
  while ((LoRa_ReadReg(REG_IRQ_FLAGS) & IRQ_TX_DONE_MASK) == 0U)
  {
    if ((HAL_GetTick() - start) > timeout_ms)
    {
      LoRa_WriteReg(REG_OP_MODE, MODE_LONG_RANGE | MODE_STDBY);
      return false;
    }
  }

  /* Clear TxDone flag and return to Standby */
  LoRa_WriteReg(REG_IRQ_FLAGS, IRQ_TX_DONE_MASK);
  LoRa_WriteReg(REG_OP_MODE, MODE_LONG_RANGE | MODE_STDBY);
  return true;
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
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */
  SH1106_Init(&hi2c1, true);
  Welcome_Screen();
  Title_Screen();

  if (!LoRa_Init(LORA_FREQ_HZ))
  {
    SH1106_Fill(0U);
    SH1106_DrawCenteredText("LORA INIT FAIL", 18, 1U);
    SH1106_DrawCenteredText("Check SPI/PC11", 36, 1U);
    SH1106_Update();
    UART_Print("ERROR: LoRa SX127x not detected (Reg 0x42 != 0x12)\r\n");
    while (1) { HAL_Delay(1000U); }
  }

  UART_Print("================================\r\n");
  UART_Print(" STM32 LORA SX1278 TX READY\r\n");
  UART_Print("================================\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    char payload[32];
    char oled_line[24];
    char uart_buf[64];

    packet_count++;
    snprintf(payload, sizeof(payload), "HELLO LORA %lu", (unsigned long)packet_count);

    bool ok = LoRa_Transmit((const uint8_t *)payload, (uint8_t)strlen(payload), 1000U);
    const char *status = ok ? "STATUS: TX OK" : "STATUS: TX FAIL";

    /* Update OLED */
    SH1106_Fill(0U);
    SH1106_DrawText("LORA TX MONITOR", 0, 0, 1U);
    SH1106_DrawHLine(0, 12, 128, 1U);
    SH1106_DrawText("FREQ: 433 MHz", 0, 19, 1U);

    snprintf(oled_line, sizeof(oled_line), "PKT: %lu", (unsigned long)packet_count);
    SH1106_DrawText(oled_line, 0, 31, 1U);

    SH1106_DrawText(payload, 0, 43, 1U);
    SH1106_DrawText(status, 0, 55, 1U);
    SH1106_Update();

    /* Print to Serial Monitor */
    snprintf(uart_buf, sizeof(uart_buf), "LoRa TX: %s | %s\r\n", payload, status);
    UART_Print(uart_buf);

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
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, TRIG_Pin|C4_Pin|C3_Pin|GPIO_PIN_11, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, C2_Pin|C1_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10|CONTROL_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : ECHO_Pin R2_Pin R3_Pin PA12 */
  GPIO_InitStruct.Pin = ECHO_Pin|R2_Pin|R3_Pin|GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : TRIG_Pin C4_Pin C3_Pin PA11 */
  GPIO_InitStruct.Pin = TRIG_Pin|C4_Pin|C3_Pin|GPIO_PIN_11;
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

  /*Configure GPIO pins : PC10 CONTROL_Pin */
  GPIO_InitStruct.Pin = GPIO_PIN_10|CONTROL_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* Configure PC11 as LoRa CS (default HIGH = deselected) */
  HAL_GPIO_WritePin(LORA_CS_PORT, LORA_CS_PIN, GPIO_PIN_SET);
  GPIO_InitStruct.Pin = LORA_CS_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(LORA_CS_PORT, &GPIO_InitStruct);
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
