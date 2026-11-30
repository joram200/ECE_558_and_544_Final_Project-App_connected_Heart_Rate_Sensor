/*
 * MicroBlaze FreeRTOS test: AXI Quad SPI (master) -> Pmod -> ESP32-S3 slave
 * Sends 16-bit frames, SPI mode 2, MSB first.
 */
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "xil_io.h"
#include "xil_printf.h"
#include "sleep.h"

/* ---- Match these to the hardware design ---- */
#define SPI_BASE          0x44A10000U
#define SPI_XFER_BITS     16    /* IP "Transaction Width": 8 or 16 */

#define USE_READY         0      /* 1 if ESP32 ready is wired to an AXI GPIO input */
#define READY_GPIO_DATA   0x40000000U  /* PLACEHOLDER: AXI GPIO data register */
#define READY_MASK        0x01U

#define FRAME_PERIOD_US   1000000U     /* 1 frame per second */

/* ---- AXI Quad SPI registers (PG153) ---- */
#define REG_SRR     0x40
#define REG_CR      0x60
#define REG_SR      0x64
#define REG_DTR     0x68
#define REG_DRR     0x6C
#define REG_SSR     0x70

#define CR_SPE          (1U << 1)
#define CR_MASTER       (1U << 2)
#define CR_CPOL         (1U << 3)   /* CPOL=1, CPHA=0 -> mode 2 */
#define CR_TXFIFO_RST   (1U << 5)
#define CR_RXFIFO_RST   (1U << 6)
#define CR_MANUAL_SS    (1U << 7)
#define CR_INHIBIT      (1U << 8)

#define SR_RX_EMPTY     (1U << 0)

#define SS_NONE         0xFFFFFFFFU
#define SS_SLAVE0       0xFFFFFFFEU

#define CR_IDLE   (CR_SPE | CR_MASTER | CR_CPOL | CR_MANUAL_SS | CR_INHIBIT)
#define SPI_TIMEOUT     1000000U

#if SPI_XFER_BITS != 8 && SPI_XFER_BITS != 16
#error "SPI_XFER_BITS must be 8 or 16"
#endif

static inline void spi_wr(uint32_t reg, uint32_t val) { Xil_Out32(SPI_BASE + reg, val); }
static inline uint32_t spi_rd(uint32_t reg)           { return Xil_In32(SPI_BASE + reg); }

static void spi_setup(void)
{
    spi_wr(REG_SRR, 0x0A);          /* software reset */
    usleep(10);
    spi_wr(REG_SSR, SS_NONE);
    spi_wr(REG_CR, CR_IDLE | CR_TXFIFO_RST | CR_RXFIFO_RST);
}

/* Shift one word. CS is controlled by the caller. */
static int spi_word(uint32_t tx, uint32_t *rx)
{
    uint32_t timeout = SPI_TIMEOUT;

    spi_wr(REG_DTR, tx);
    spi_wr(REG_CR, CR_IDLE & ~CR_INHIBIT);      /* start clocking */

    while (spi_rd(REG_SR) & SR_RX_EMPTY) {
        if (--timeout == 0) {
            spi_wr(REG_CR, CR_IDLE);
            return -1;
        }
    }

    *rx = spi_rd(REG_DRR);
    spi_wr(REG_CR, CR_IDLE);
    return 0;
}

/* One 16-bit frame with CS held low for all 16 clocks */
static int spi_frame16(uint16_t tx, uint16_t *rx)
{
    int status;
    uint32_t r0 = 0;

    spi_wr(REG_CR, CR_IDLE | CR_TXFIFO_RST | CR_RXFIFO_RST);
    spi_wr(REG_SSR, SS_SLAVE0);
    usleep(5);                                  /* CS setup */

#if SPI_XFER_BITS == 16
    status = spi_word(tx, &r0);
    *rx = (uint16_t)r0;
#else
    uint32_t r1 = 0;
    status = spi_word(tx >> 8, &r0);            /* high byte first */
    if (status == 0) {
        status = spi_word(tx & 0xFF, &r1);
    }
    *rx = (uint16_t)(((r0 & 0xFF) << 8) | (r1 & 0xFF));
#endif

    usleep(5);                                  /* CS hold */
    spi_wr(REG_SSR, SS_NONE);
    return status;
}

/* Returns 0 when the ESP32 is ready, -1 on timeout */
static int wait_ready(void)
{
#if USE_READY
    TickType_t start = xTaskGetTickCount();

    while (!(Xil_In32(READY_GPIO_DATA) & READY_MASK)) {
        if ((xTaskGetTickCount() - start) >= pdMS_TO_TICKS(5000)) {
            return -1;
        }
        vTaskDelay(1);      /* one tick */
    }
#endif
    return 0;               /* if USE_READY is 0, relies on FRAME_PERIOD_US */
}

/* Two bytes -> one 16-bit frame. 'high' is shifted out first. */
static uint16_t pack_bytes(uint8_t high, uint8_t low)
{
    return (uint16_t)(((uint16_t)high << 8) | low);
}

static void send_and_report(uint16_t value)
{
    uint16_t rx = 0;

    if (wait_ready() != 0) {
        xil_printf("ready timeout, skipped %d\r\n", value);
    } else if (spi_frame16(value, &rx) != 0) {
        xil_printf("SPI timeout, reinitializing\r\n");
        spi_setup();
    } else {
        xil_printf("TX 0x%04x (%d)  RX 0x%04x\r\n", value, value, rx);
    }

    /* Long gap: lets ready drop and the ESP32 queue the next frame */
    vTaskDelay(pdMS_TO_TICKS(FRAME_PERIOD_US / 1000));
}

static void spi_test_task(void *arg)
{
    (void)arg;
    static const uint8_t patterns[][2] = {      /* { high, low } */
        { 0x12, 0x34 }, { 0xA5, 0x5A }, { 0x80, 0x01 },
        { 0x00, 0xFF }, { 0xFF, 0x00 }
    };
    uint8_t bpm = 60;

    xil_printf("\r\nESP32 SPI slave test\r\n");
    spi_setup();
    vTaskDelay(pdMS_TO_TICKS(5000));    /* allow ESP32 boot, Wi-Fi and MQTT */

    xil_printf("Phase 1: bit and byte order patterns\r\n");
    for (unsigned i = 0; i < sizeof(patterns) / sizeof(patterns[0]); i++) {
        send_and_report(pack_bytes(patterns[i][0], patterns[i][1]));
    }

    /* Placeholder data: high = 0, low = ramp. Replace with the real two bytes. */
    xil_printf("Phase 2: ramp 60..120\r\n");
    for (;;) {
        send_and_report(pack_bytes(0x00, bpm));
        bpm = (bpm >= 120) ? 60 : (uint8_t)(bpm + 1);
    }
}

int main(void)
{
    /* Stack depth is in words in this port */
    if (xTaskCreate(spi_test_task, "spi_test", 1024, NULL,
                    tskIDLE_PRIORITY + 1, NULL) != pdPASS) {
        xil_printf("task create failed\r\n");
        return -1;
    }

    vTaskStartScheduler();

    for (;;) { }    /* reached only if the scheduler fails to start */
}
