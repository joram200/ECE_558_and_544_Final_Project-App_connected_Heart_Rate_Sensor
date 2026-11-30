#include "driver/gpio.h"

#ifndef DS_SSD1306_H
#define DS_SSD1306_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef enum {
    PRINT,
    WAVEFORM,
}ssd1306_taskSel_t;

typedef struct {
    TaskHandle_t notify;
}ssd1306_handles_t;
typedef struct {
    gpio_port_t scl_io;
    gpio_port_t sda_io;
    uint32_t i2c_clock_rate;
    ssd1306_handles_t handle;
}ssd1306_cfg_t;
typedef struct {
    _Atomic uint8_t level; //atomic for values shared between tasks use queue if update structs
    uint8_t max;
    uint32_t speed_ms;
}ssd1306_waveform_t;
typedef struct {
    ssd1306_taskSel_t taskSel; 
    ssd1306_cfg_t cfg;
    ssd1306_waveform_t wave;
    char * string;
}ssd1306_t;

extern ssd1306_t g_oled;

esp_err_t ssd1306_init(void);

/**
 * @brief Prints string to SSD1306 display
 *      -   Adafruit GFX font[] used to convert characters of the string to pixels 
 *      -   8x8 pixel per char
 *
 * @param[in] s       string to display via buffer
 *                    max length 128
 * 
 * @return
 *  -   no return
 *  
 */
void ssd1306_print(char *s);

/// @brief old?

typedef struct {
    union {             //alias member name
        char *out;
        char *l0;
    };
    char *l1;
    char *l2;
    char *l3;
    char *l4;
    char *l5;
    char *l6;
    char *l7;
} disp_line_t;

extern disp_line_t disp;


#endif