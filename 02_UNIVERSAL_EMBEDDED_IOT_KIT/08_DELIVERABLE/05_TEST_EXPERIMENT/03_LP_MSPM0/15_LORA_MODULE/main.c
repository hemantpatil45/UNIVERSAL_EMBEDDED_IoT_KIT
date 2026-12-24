#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/* ============================================================================
 * LORA PIN & RADIO CONFIGURATION (MANUAL NSS ON PB0)
 * ============================================================================ */
#define LORA_CS_PORT         GPIO_GRP_1_PORT
#define LORA_CS_PIN          GPIO_GRP_1_CS_PIN   /* PB0 */

#define LORA_FREQ_HZ         433000000UL         /* 433 MHz (Ra-02 / SX1278) */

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

/* Operating Modes & Flags */
#define MODE_LONG_RANGE      0x80U
#define MODE_SLEEP           0x00U
#define MODE_STDBY           0x01U
#define MODE_TX              0x03U
#define IRQ_TX_DONE_MASK     0x08U

static volatile uint32_t ms_ticks = 0U;
static uint32_t packet_count = 0U;
static uint8_t last_ver_byte = 0x00U;

void SysTick_Handler(void)
{
    ms_ticks++;
}

static void delay_ms(uint32_t ms)
{
    uint32_t start = ms_ticks;
    while ((ms_ticks - start) < ms) {
    }
}

/* ============================================================================
 * NSS (PB0) FRAMING HELPERS
 * ============================================================================ */
static inline void nss_high(void)
{
    DL_GPIO_setPins(LORA_CS_PORT, LORA_CS_PIN);
    delay_cycles(128U); /* ~4 us idle time between transactions */
}

static inline void nss_low(void)
{
    DL_GPIO_clearPins(LORA_CS_PORT, LORA_CS_PIN);
    delay_cycles(128U); /* ~4 us setup time before first SCLK edge */
}

/* ============================================================================
 * OLED SCREENS
 * ============================================================================ */
static void Welcome_Screen(void)
{
    OLED_Clear();
    OLED_SetCursor(5, 0);
    OLED_Print("Welcome to");
    OLED_SetCursor(6, 2);
    OLED_Print("AKADEMIKA");
    OLED_SetCursor(4, 4);
    OLED_Print("LAB SOLUTIONS");
    OLED_SetCursor(2, 6);
    OLED_Print("EMBEDDED IoT KIT");
    OLED_Update();
    delay_ms(3000U);
}

static void Title_Screen(void)
{
    OLED_Clear();
    OLED_SetCursor(3, 2);
    OLED_Print("LORA EXPERIMENT");
    OLED_SetCursor(3, 4);
    OLED_Print("SX1278 TX MODE");
    OLED_Update();
    delay_ms(3000U);
}

/* ============================================================================
 * SPI_0 LOW-LEVEL BYTE EXCHANGE & SX1278 DRIVER
 * ============================================================================ */
static void spi0_flush_rx(void)
{
    while (!DL_SPI_isRXFIFOEmpty(SPI_0_INST)) {
        (void)DL_SPI_receiveData8(SPI_0_INST);
    }
}

static uint8_t spi0_xfer8(uint8_t tx_byte)
{
    while (DL_SPI_isTXFIFOFull(SPI_0_INST)) {
    }
    DL_SPI_transmitData8(SPI_0_INST, tx_byte);

    uint32_t start = ms_ticks;
    while (DL_SPI_isRXFIFOEmpty(SPI_0_INST)) {
        if ((ms_ticks - start) > 50U) {
            return 0x00U;
        }
    }

    uint8_t rx_byte = DL_SPI_receiveData8(SPI_0_INST);

    while (DL_SPI_isBusy(SPI_0_INST)) {
    }

    return rx_byte;
}

static uint8_t LoRa_ReadReg(uint8_t addr)
{
    spi0_flush_rx();
    nss_low();                                  /* HIGH -> LOW starts SPI frame */
    (void)spi0_xfer8((uint8_t)(addr & 0x7FU));  /* Bit 7 = 0 for Read */
    uint8_t val = spi0_xfer8(0x00U);            /* Dummy byte to clock in data */
    nss_high();                                 /* LOW -> HIGH ends SPI frame */
    return val;
}

static void LoRa_WriteReg(uint8_t addr, uint8_t val)
{
    spi0_flush_rx();
    nss_low();                                  /* HIGH -> LOW starts SPI frame */
    (void)spi0_xfer8((uint8_t)(addr | 0x80U));  /* Bit 7 = 1 for Write */
    (void)spi0_xfer8(val);                      /* Data byte */
    nss_high();                                 /* LOW -> HIGH ends SPI frame */
}

static bool LoRa_Init(uint32_t freq_hz)
{
    nss_high();
    delay_ms(20U);

    /* Read version register (0x42 must return 0x12) */
    for (uint8_t attempt = 0U; attempt < 3U; attempt++) {
        last_ver_byte = LoRa_ReadReg(REG_VERSION);
        if (last_ver_byte == 0x12U) {
            break;
        }
        delay_ms(10U);
    }

    if (last_ver_byte != 0x12U) {
        return false;
    }

    /* Enter Sleep mode with LoRa bit enabled */
    LoRa_WriteReg(REG_OP_MODE, MODE_LONG_RANGE | MODE_SLEEP);
    delay_ms(10U);

    /* Set Carrier Frequency: Frf = (freq_hz * 2^19) / 32000000 */
    uint64_t frf = (((uint64_t)freq_hz) << 19) / 32000000ULL;
    LoRa_WriteReg(REG_FRF_MSB, (uint8_t)(frf >> 16));
    LoRa_WriteReg(REG_FRF_MID, (uint8_t)(frf >> 8));
    LoRa_WriteReg(REG_FRF_LSB, (uint8_t)(frf >> 0));

    /* FIFO base addresses */
    LoRa_WriteReg(REG_FIFO_TX_BASE, 0x00U);
    LoRa_WriteReg(REG_FIFO_RX_BASE, 0x00U);

    /* BW = 125 kHz, CR = 4/5, Explicit Header, SF = 7, CRC ON */
    LoRa_WriteReg(REG_MODEM_CONFIG_1, 0x72U);
    LoRa_WriteReg(REG_MODEM_CONFIG_2, 0x74U);

    /* Preamble = 8 symbols, Sync Word = 0x12 */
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
    LoRa_WriteReg(REG_OP_MODE, MODE_LONG_RANGE | MODE_STDBY);
    LoRa_WriteReg(REG_FIFO_ADDR_PTR, 0x00U);
    LoRa_WriteReg(REG_PAYLOAD_LENGTH, len);

    for (uint8_t i = 0U; i < len; i++) {
        LoRa_WriteReg(REG_FIFO, data[i]);
    }

    LoRa_WriteReg(REG_IRQ_FLAGS, 0xFFU);
    LoRa_WriteReg(REG_OP_MODE, MODE_LONG_RANGE | MODE_TX);

    uint32_t start = ms_ticks;
    while ((LoRa_ReadReg(REG_IRQ_FLAGS) & IRQ_TX_DONE_MASK) == 0U) {
        if ((ms_ticks - start) > timeout_ms) {
            LoRa_WriteReg(REG_OP_MODE, MODE_LONG_RANGE | MODE_STDBY);
            return false;
        }
    }

    LoRa_WriteReg(REG_IRQ_FLAGS, IRQ_TX_DONE_MASK);
    LoRa_WriteReg(REG_OP_MODE, MODE_LONG_RANGE | MODE_STDBY);
    return true;
}

/* ============================================================================
 * MAIN PROGRAM
 * ============================================================================ */
int main(void)
{
    SYSCFG_DL_init();

    /* Slow SPI_0 to 250 kHz (4 MHz MFCLK / ((1 + 7) * 2)) for clean jumper signals */
    DL_SPI_disable(SPI_0_INST);
    DL_SPI_setBitRateSerialClockDivider(SPI_0_INST, 7U);
    DL_SPI_enable(SPI_0_INST);

    /* 1 ms SysTick timer */
    SysTick_Config(CPUCLK_FREQ / 1000U);

    /* Keep PB0 HIGH (idle) at boot so LoRa_ReadReg generates a clean HIGH->LOW edge */
    nss_high();

    /* Stabilize OLED, SPI bus, and SX1278 power */
    delay_ms(1000U);

    OLED_Init();
    OLED_Clear();

    Welcome_Screen();
    Title_Screen();

    if (!LoRa_Init(LORA_FREQ_HZ)) {
        char err_line[24];
        OLED_Clear();
        OLED_SetCursor(2, 1);
        OLED_Print("LORA INIT FAIL");
        OLED_SetCursor(0, 3);
        OLED_Print("CHK PB9/8/7/0");
        snprintf(err_line, sizeof(err_line), "VER 0x42: 0x%02X", (unsigned int)last_ver_byte);
        OLED_SetCursor(0, 5);
        OLED_Print(err_line);
        OLED_Update();

        while (1) {
            delay_ms(1000U);
        }
    }

    char payload[32];
    char oled_line[24];

    while (1) {
        packet_count++;
        snprintf(payload, sizeof(payload), "HELLO LORA %lu", (unsigned long)packet_count);

        bool ok = LoRa_Transmit((const uint8_t *)payload, (uint8_t)strlen(payload), 1000U);
        const char *status = ok ? "STATUS: TX OK" : "STATUS: TX FAIL";

        OLED_Clear();
        OLED_SetCursor(0, 0);
        OLED_Print("LORA TX MONITOR");
        OLED_SetCursor(0, 1);
        OLED_Print("---------------------");
        OLED_SetCursor(0, 2);
        OLED_Print("FREQ: 433 MHz");

        snprintf(oled_line, sizeof(oled_line), "PKT: %lu", (unsigned long)packet_count);
        OLED_SetCursor(0, 4);
        OLED_Print(oled_line);

        OLED_SetCursor(0, 5);
        OLED_Print(payload);

        OLED_SetCursor(0, 7);
        OLED_Print(status);
        OLED_Update();

        delay_ms(1000U);
    }
}