#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_check.h"
#include "driver/i2c_master.h"
#include "ds_config.h"
#include "ds_i2c.h"


i2c_handles_t i2c;

esp_err_t i2c_master_init(void)
{
    if (i2c.isInitialized) {
        return ESP_OK;
    }
    i2c.mutex = xSemaphoreCreateMutex();
    configASSERT(i2c.mutex);

    //config the bus/master
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = GPIO_I2C_SCL,
        .sda_io_num = GPIO_I2C_SDA,
        .glitch_ignore_cnt = 7,         //glitch filter for i2c
        .flags.enable_internal_pullup = true,
    };
    //initialize master bus
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_mst_config, &i2c.bus_handle));
    i2c.isInitialized = true;
    return ESP_OK;
}

esp_err_t i2c_mutex_transmit(i2c_master_dev_handle_t dev_handle,
                             const uint8_t *data, size_t len)
{
    xSemaphoreTake(i2c.mutex, portMAX_DELAY);
    esp_err_t ret = i2c_master_transmit(dev_handle, data, len, I2C_XFER_TIMEOUT_MS);
    xSemaphoreGive(i2c.mutex);
    return ret;
}

esp_err_t i2c_mutex_transmit_receive(i2c_master_dev_handle_t dev_handle,
                                     const uint8_t *tx, size_t tx_len,
                                     uint8_t *rx, size_t rx_len)
{
    xSemaphoreTake(i2c.mutex, portMAX_DELAY);
    esp_err_t ret = i2c_master_transmit_receive(dev_handle, tx, tx_len, rx, rx_len,
                                                I2C_XFER_TIMEOUT_MS);
    xSemaphoreGive(i2c.mutex);
    return ret;
}