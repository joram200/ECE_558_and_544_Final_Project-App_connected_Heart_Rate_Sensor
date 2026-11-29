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

enum { FIFO_CAPACITY = 16, SAMPLE_DELAY_US = 2000 };
static uint32_t entries[FIFO_CAPACITY];
static _Atomic uint32_t write_pos;
static _Atomic uint32_t read_pos;
static XSpi ad1_spi;
static XSpi esp32_spi;
// The SPI driver needs aligned buffers that remain valid until the ISR completes.
static u16 ad1_tx_word;
static u16 ad1_rx_word;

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

static int init_spi_master(XSpi *spi, UINTPTR base_address)
{
    int status = XSpi_Initialize(spi, base_address);
    if (status != XST_SUCCESS)
        return status;

    // Zero CPOL and CPHA select SPI mode 0. Bit order defaults to MSB first.
    status = XSpi_SetOptions(spi, XSP_MASTER_OPTION | XSP_MANUAL_SSELECT_OPTION);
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
    int status = init_spi_master(&ad1_spi, XPAR_AXI_QUAD_SPI_0_BASEADDR);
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
    return init_spi_master(&esp32_spi, XPAR_AXI_QUAD_SPI_1_BASEADDR);
}

static int send_sample_to_esp32(uint32_t sample)
{
    // Two bytes per CS assertion, most significant byte first.
    u8 tx[] = { (u8)(sample >> 8), (u8)sample };
    return XSpi_Transfer(&esp32_spi, tx, NULL, sizeof(tx));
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

    // The first frame wakes the AD7476A if it powered up in power-down.
    bool discard_startup_sample = true;
    while (true) 
    {
        status = start_ad1_conversion();
        if (status != XST_SUCCESS) 
        {
            xil_printf("AD1 SPI transfer failed to start: %d\r\n", status);
            return status;
        }

        uint32_t sample;
        while (!fifo_try_pop(&sample))
            usleep(100);

        if (discard_startup_sample) 
        {
            discard_startup_sample = false;
        } 
        else 
        {
            status = send_sample_to_esp32(sample);
            if (status != XST_SUCCESS) 
            {
                xil_printf("ESP32 SPI transfer failed: %d\r\n", status);
                return status;
            }
        }

        usleep(SAMPLE_DELAY_US);
    }
}
