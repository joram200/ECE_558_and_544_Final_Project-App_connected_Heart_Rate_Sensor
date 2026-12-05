#include "sleep.h"
#include "xil_printf.h"
#include "xil_types.h"
#include "xstatus.h"
#include "xiltimer.h"
#include "xil_exception.h"
#include "xinterrupt_wrap.h"
#include "xparameters.h"
#include "xspi.h"

#include <stddef.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <stdint.h>

enum {
    FIFO_CAPACITY = 16,
    SAMPLE_PERIOD_US = 2000,
    AD1_TIMEOUT_US = 20000,
    TICKS_PER_US = COUNTS_PER_SECOND / 1000000U,
    SAMPLE_PERIOD_TICKS = SAMPLE_PERIOD_US * TICKS_PER_US,
    PULSE_SETTLE_SAMPLES = 1000000U / SAMPLE_PERIOD_US,
    PULSE_CONFIRM_SAMPLES = 10,
    PULSE_MIN_ADC_COUNTS = 12, // Minimum excursion above the tracked baseline.
    MIN_BPM = 30,
    MAX_BPM = 220,
    SLOW_BEAT_MARGIN_TICKS = 30000U * TICKS_PER_US,
    NO_PULSE_TICKS = 3U * COUNTS_PER_SECOND,
    FILTER_SCALE = 1 << 16
};

#define TICKS_PER_MINUTE (60ULL * COUNTS_PER_SECOND)

typedef struct {
    int32_t filtered;
    int32_t baseline;
    int32_t envelope;
    uint32_t crossing_tick;
    uint32_t last_beat_tick;
    uint32_t average_interval;
    unsigned int settle_samples;
    unsigned int high_samples;
    bool armed;
    bool have_beat;
    uint8_t bpm;
} PulseDetector;

static uint32_t entries[FIFO_CAPACITY];
static _Atomic uint32_t write_pos;
static _Atomic uint32_t read_pos;
static XSpi ad1_spi;
static XSpi esp32_spi;
// The SPI driver needs aligned buffers that remain valid until the ISR completes.
static u16 ad1_tx_word;
static u16 ad1_rx_word;

static uint32_t timer_ticks(void)
{
    XTime ticks;
    XTime_GetTime(&ticks);
    // Unsigned 32-bit subtraction handles the AXI timer wrapping between samples.
    return (uint32_t)ticks;
}

// Return true when a new BPM estimate is ready or a prior estimate has expired.
static bool update_pulse(PulseDetector *pulse, uint32_t sample, uint32_t tick)
{
    int32_t input = (int32_t)sample * FILTER_SCALE;
    if (pulse->settle_samples == PULSE_SETTLE_SAMPLES)
    {
        pulse->filtered = input;
        pulse->baseline = input;
    }

    // Keep fractional ADC counts so the filters can track small changes.
    pulse->filtered += (input - pulse->filtered) / 8;
    pulse->baseline += (pulse->filtered - pulse->baseline) / 256;
    int32_t ac = pulse->filtered - pulse->baseline;

    pulse->envelope -= pulse->envelope / 512;
    if (ac > pulse->envelope)
        pulse->envelope = ac;

    int32_t threshold = pulse->envelope / 2;
    if (threshold < PULSE_MIN_ADC_COUNTS * FILTER_SCALE)
        threshold = PULSE_MIN_ADC_COUNTS * FILTER_SCALE;

    if (pulse->settle_samples != 0)
    {
        --pulse->settle_samples;
        return false;
    }

    if (pulse->have_beat && tick - pulse->last_beat_tick >= NO_PULSE_TICKS)
    {
        bool report_loss = pulse->bpm != 0;
        pulse->have_beat = false;
        pulse->average_interval = 0;
        pulse->bpm = 0;
        if (report_loss)
            return true;
    }

    // Rearm only after the signal falls below the lower threshold.
    if (!pulse->armed)
    {
        pulse->armed = ac <= threshold / 2;
        return false;
    }

    if (ac < threshold)
    {
        pulse->high_samples = 0;
        return false;
    }

    // Require a sustained crossing to reject narrow spikes, and time its onset.
    if (pulse->high_samples == 0)
        pulse->crossing_tick = tick;
    if (++pulse->high_samples < PULSE_CONFIRM_SAMPLES)
        return false;

    pulse->armed = false;
    pulse->high_samples = 0;

    if (!pulse->have_beat)
    {
        pulse->have_beat = true;
        pulse->last_beat_tick = pulse->crossing_tick;
        return false;
    }

    uint32_t interval = pulse->crossing_tick - pulse->last_beat_tick;
    // Allow a small timing margin for shifts in the threshold-crossing time.
    if (interval + 2U * SAMPLE_PERIOD_TICKS < TICKS_PER_MINUTE / MAX_BPM)
        return false;

    pulse->last_beat_tick = pulse->crossing_tick;
    if (interval > TICKS_PER_MINUTE / MIN_BPM + SLOW_BEAT_MARGIN_TICKS)
    {
        bool report_loss = pulse->bpm != 0;
        pulse->average_interval = 0;
        pulse->bpm = 0;
        return report_loss;
    }

    if (pulse->average_interval == 0)
        pulse->average_interval = interval;
    else
        pulse->average_interval = (3U * pulse->average_interval + interval + 2U) / 4U;

    uint32_t bpm = (TICKS_PER_MINUTE + pulse->average_interval / 2U)
                   / pulse->average_interval;
    pulse->bpm = (uint8_t)(bpm > MAX_BPM ? MAX_BPM : bpm);
    return true;
}

bool fifo_try_push(uint32_t value)
{
    uint32_t write = atomic_load_explicit(&write_pos, memory_order_relaxed);
    uint32_t read = atomic_load_explicit(&read_pos, memory_order_acquire);

    if (write - read == FIFO_CAPACITY)
        return false;

    entries[write % FIFO_CAPACITY] = value;
    atomic_store_explicit(&write_pos, write + 1, memory_order_release);
    return true;
}

bool fifo_try_pop(uint32_t *value)
{
    uint32_t read = atomic_load_explicit(&read_pos, memory_order_relaxed);
    uint32_t write = atomic_load_explicit(&write_pos, memory_order_acquire);

    if (read == write)
        return false;

    *value = entries[read % FIFO_CAPACITY];
    atomic_store_explicit(&read_pos, read + 1, memory_order_release);
    return true;
}

static int init_spi_master(XSpi *spi, UINTPTR base_address, u32 clock_options)
{
    int status = XSpi_Initialize(spi, base_address);
    if (status != XST_SUCCESS)
        return status;

    status = XSpi_SetOptions(spi, XSP_MASTER_OPTION | XSP_MANUAL_SSELECT_OPTION
                            | clock_options);
    if (status != XST_SUCCESS)
        return status;

    status = XSpi_Start(spi);
    if (status != XST_SUCCESS)
        return status;

    // Keep interrupts masked until the application installs a handler.
    XSpi_IntrGlobalDisable(spi);
    return XSpi_SetSlaveSelect(spi, 0x01U);
}

static void ad1_spi_status_handler(void *callback_ref, u32 event, unsigned int byte_count)
{
    const u16 *sample = callback_ref;
    if (event == XST_SPI_TRANSFER_DONE && byte_count == sizeof(*sample))
    {
        // Drop the newest sample if the FIFO is full.
        (void)fifo_try_push(*sample & 0x0FFFU);
    }
}

static int init_ad1_spi(void)
{
    // AD1 uses SPI mode 0.
    int status = init_spi_master(&ad1_spi, XPAR_AXI_QUAD_SPI_0_BASEADDR, 0);
    if (status != XST_SUCCESS)
        return status;

    XSpi_SetStatusHandler(&ad1_spi, &ad1_rx_word, ad1_spi_status_handler);
    status = XSetupInterruptSystem(&ad1_spi, &XSpi_InterruptHandler,
                                   XPAR_AXI_QUAD_SPI_0_INTERRUPTS,
                                   XPAR_AXI_QUAD_SPI_0_INTERRUPT_PARENT,
                                   XINTERRUPT_DEFAULT_PRIORITY);
    if (status != XST_SUCCESS)
        return status;

    XSpi_IntrGlobalEnable(&ad1_spi);
    return XST_SUCCESS;
}

static int start_ad1_conversion(void)
{
    return XSpi_Transfer(&ad1_spi, (u8 *)&ad1_tx_word, (u8 *)&ad1_rx_word,
                         sizeof(ad1_tx_word));
}

static int init_esp32_spi(void)
{
    // The ESP32 bridge expects SPI mode 2 (CPOL=1, CPHA=0).
    return init_spi_master(&esp32_spi, XPAR_AXI_QUAD_SPI_1_BASEADDR,
                           XSP_CLK_ACTIVE_LOW_OPTION);
}

static int send_bpm_to_esp32(uint8_t bpm)
{
    // One unsigned byte per CS assertion. Zero indicates a lost pulse.
    u8 tx = bpm;
    return XSpi_Transfer(&esp32_spi, &tx, NULL, sizeof(tx));
}

int main(void)
{
    int status = init_ad1_spi();
    if (status != XST_SUCCESS)
    {
        xil_printf("AD1 SPI initialization failed: %d\r\n", status);
        return status;
    }

    status = init_esp32_spi();
    if (status != XST_SUCCESS)
    {
        xil_printf("ESP32 SPI initialization failed: %d\r\n", status);
        return status;
    }

    // Initialize the BSP sleep path before taking the first timer timestamp.
    usleep(1);

    // The first frame wakes the AD7476A if it powered up in power-down.
    bool discard_startup_sample = true;
    PulseDetector pulse = { .settle_samples = PULSE_SETTLE_SAMPLES };
    while (true)
    {
        //xil_printf("loop im alive\r\n");
        uint32_t sample_tick = timer_ticks();
        status = start_ad1_conversion();
        if (status != XST_SUCCESS)
        {
            xil_printf("AD1 SPI transfer failed to start: %d\r\n", status);
            return status;
        }

        uint32_t sample;
        while (!fifo_try_pop(&sample))
        {
            if (timer_ticks() - sample_tick >= AD1_TIMEOUT_US * TICKS_PER_US)
            {
                xil_printf("AD1 SPI transfer timed out\r\n");
                return XST_FAILURE;
            }
            usleep(100);
        }

        if (discard_startup_sample)
        {
            discard_startup_sample = false;
        }
        else if (update_pulse(&pulse, sample, sample_tick))
        {
            status = send_bpm_to_esp32(pulse.bpm);
            if (status != XST_SUCCESS)
            {
                xil_printf("ESP32 SPI transfer failed: %d\r\n", status);
                return status;
            }
            //BPM = frequency in Hz × 60
            xil_printf("BPM: %d\r\n", (int)pulse.bpm);
        }

        uint32_t elapsed = timer_ticks() - sample_tick;
        if (elapsed < SAMPLE_PERIOD_TICKS)
            usleep((SAMPLE_PERIOD_TICKS - elapsed + TICKS_PER_US - 1U) / TICKS_PER_US);
    }
}
