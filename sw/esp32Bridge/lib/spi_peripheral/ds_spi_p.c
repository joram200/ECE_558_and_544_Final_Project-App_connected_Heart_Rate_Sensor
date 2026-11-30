#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "driver/spi_slave.h"
#include "ds_spi_p.h"
#include "ds_config.h"
#include "esp_log.h"

#define SPI_PERIPHERAL_USED  SPI3_HOST
#define TASK_SPI_PRIORITY    5
#define SPI_TRANS_LENGTH 8

static void vTask_SPI(void *CallBackRef);
static esp_err_t spi_queue_transasaction (void); 
static void onSetup(spi_slave_transaction_t *trans);
static void onDone(spi_slave_transaction_t *trans);


static const char *TAG = "SPI_PERIPHERAL";


//public 
esp_err_t spi_p_init(void);
spi_file_handle_t SPIpdev; 


esp_err_t spi_p_init(void){
    esp_err_t ret;
    //GPIO CONFIGS
    gpio_config_t ready_cfg = {
        .pin_bit_mask = 1ULL << GPIO_GPIO,
        .mode = GPIO_MODE_OUTPUT,
    };
    ret = gpio_config(&ready_cfg);
    if (ret != ESP_OK) {
        return ret;
    }
    gpio_set_pull_mode(GPIO_SPI_MOSI, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(GPIO_SPI_CLK,  GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(GPIO_SPI_CS,   GPIO_PULLUP_ONLY);

    //SPI CONFIGS
    spi_bus_config_t buscfg = {
        .mosi_io_num = GPIO_SPI_MOSI,
        .miso_io_num = GPIO_SPI_MISO, 
        .sclk_io_num = GPIO_SPI_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096,
    };
    spi_slave_interface_config_t slavecfg = {
        .spics_io_num = GPIO_SPI_CS,
        .queue_size = 1,
        .mode = 2,
        .post_setup_cb = onSetup,
        .post_trans_cb = onDone

    };

    ret = spi_slave_initialize(SPI_PERIPHERAL_USED, &buscfg, &slavecfg, SPI_DMA_DISABLED);
    if (ret != ESP_OK) {
        ESP_LOGE("SPI", "slave init failed: %s", esp_err_to_name(ret));
    return ret;
    }
 
    ESP_LOGI("SPI2", "SPI peripheral bus initialized and device attached");

    //TASK and QUEUE related itemsSPIpdev
    SPIpdev.rx_queue = xQueueCreate(1, sizeof(uint16_t));
    SPIpdev.tx_queue = xQueueCreate(10, sizeof(uint16_t));
    uint8_t err = xTaskCreate(vTask_SPI,TAG,4096, NULL, TASK_SPI_PRIORITY, NULL);
    
    if (SPIpdev.rx_queue == NULL || SPIpdev.tx_queue == NULL || err != pdPASS) {
    return ESP_ERR_NO_MEM;
    }

    return ret;
}

static void vTask_SPI (void *CallBackRef){
    (void) CallBackRef;
    for(;;){
        esp_err_t ret = spi_queue_transasaction();  //this blocks until new transaction
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "transaction failed: %s", esp_err_to_name(ret));
        } else if (SPIpdev.onSPINotify != NULL) {
            xTaskNotifyGive(SPIpdev.onSPINotify);
        } 
    }
}


static esp_err_t spi_queue_transasaction ()
{
    uint8_t tx[4] = {0};
    uint8_t rx[4] = {0};

    uint16_t tx_value = 0;
    xQueueReceive(SPIpdev.tx_queue,&tx_value, 0);
    tx[0] = tx_value >> 8;
    tx[1] = tx_value & 0xFF;

    spi_slave_transaction_t t = {
        .length = SPI_TRANS_LENGTH,        // bits, not bytes
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    //this slave_transmit blocks until CS is called
    esp_err_t ret = spi_slave_transmit(SPI_PERIPHERAL_USED, &t, portMAX_DELAY);
    if (ret != ESP_OK) {
        return ret;
    }

    if (t.trans_len != SPI_TRANS_LENGTH) {
        // master didn't clock exactly 16 bits
        ESP_LOGW(TAG, "got %u bits, rx=%02X %02X",
                 (unsigned)t.trans_len, rx[0], rx[1]);
        return ESP_ERR_INVALID_SIZE;   
    }
    
    uint16_t reading = (uint16_t)rx[0] ;
    xQueueOverwrite(SPIpdev.rx_queue, &reading);

    return ESP_OK;
}

static void IRAM_ATTR onSetup(spi_slave_transaction_t *trans)
{
    gpio_set_level(GPIO_GPIO, 1);
}

static void IRAM_ATTR onDone(spi_slave_transaction_t *trans)
{
    gpio_set_level(GPIO_GPIO, 0);
}