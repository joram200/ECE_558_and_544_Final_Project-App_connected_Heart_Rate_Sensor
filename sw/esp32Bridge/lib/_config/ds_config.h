

#ifndef DS_CONFIG_H
#define DS_CONFIG_H

#include "sdkconfig.h"
#include "driver/gpio.h"

// Kconfig equivalent task controls
#define SSD1306_TASK_WAVE_UPDATE_MS 1000
#define TASK_UPDATE_BMP_MS 1000

// i2c timeout
#define I2C_XFER_TIMEOUT_MS 100

// This is a rudamentary device tree source, freeRtos does not support .dts

#if CONFIG_IDF_TARGET_ESP32S3

    #define GPIO_I2C_SCL            GPIO_NUM_9
    #define GPIO_I2C_SDA            GPIO_NUM_10

    #define SPI_PERIPHERAL_USED     SPI3_HOST
    #define GPIO_SPI_CS             GPIO_NUM_11
    #define GPIO_SPI_MOSI           GPIO_NUM_12
    #define GPIO_SPI_MISO           GPIO_NUM_13
    #define GPIO_SPI_CLK            GPIO_NUM_14
    #define GPIO_GPIO               GPIO_NUM_15   // ready line

#elif CONFIG_IDF_TARGET_ESP32C3

    #define GPIO_I2C_SCL  GPIO_NUM_4
    #define GPIO_I2C_SDA  GPIO_NUM_3

    #define SPI_PERIPHERAL_USED     SPI2_HOST
    #define GPIO_SPI_CS             GPIO_NUM_10   
    #define GPIO_SPI_MOSI           GPIO_NUM_7
    #define GPIO_SPI_MISO           GPIO_NUM_2
    #define GPIO_SPI_CLK            GPIO_NUM_6
    #define GPIO_GPIO               GPIO_NUM_2   

#elif CONFIG_IDF_TARGET_ESP32   // Pmod ESP32

    #define GPIO_I2C_SCL            GPIO_NUM_NC
    #define GPIO_I2C_SDA            GPIO_NUM_NC

    #define SPI_PERIPHERAL_USED     SPI3_HOST
    #define GPIO_SPI_CS             GPIO_NUM_5
    #define GPIO_SPI_MOSI           GPIO_NUM_23
    #define GPIO_SPI_MISO           GPIO_NUM_19
    #define GPIO_SPI_CLK            GPIO_NUM_18
    #define GPIO_GPIO               GPIO_NUM_32   // ready line

#else
    #error "Unsupported target"
#endif

#endif /* DS_CONFIG_H */