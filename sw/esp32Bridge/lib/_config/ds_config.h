#ifndef DS_CONFIG_H
#define DS_CONFIG_H

#include "driver/gpio.h"


//ssd1306
#define SSD1306_DEFAULT_SCL_IO GPIO_NUM_9
#define SSD1306_DEFAULT_SDA_IO GPIO_NUM_10 
#define SSD1306_TASK_WAVE_UPDATE_MS 100


// Configs for esp32-32 spi peripheral this follows SPI3 of esp doctumentation 
/*
#define GPIO_SPI_CS          GPIO_NUM_5
#define GPIO_SPI_MOSI        GPIO_NUM_23
#define GPIO_SPI_MISO        GPIO_NUM_19
#define GPIO_SPI_CLK         GPIO_NUM_18
#define GPIO_GPIO            GPIO_NUM_32 // ready line
*/

// Configs for esp32-S3 spi peripheral
#define GPIO_SPI_CS          GPIO_NUM_11
#define GPIO_SPI_MOSI        GPIO_NUM_12
#define GPIO_SPI_MISO        GPIO_NUM_13
#define GPIO_SPI_CLK         GPIO_NUM_14
#define GPIO_GPIO            GPIO_NUM_15  


#endif