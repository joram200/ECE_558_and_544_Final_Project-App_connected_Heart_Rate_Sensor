#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

static volatile uint32_t cs_edges, sck_edges, mosi_edges;

static void count_edge(void *arg)
{
    (*(volatile uint32_t *)arg)++;
}

void spi_pin_check(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << 11) | (1ULL << 12) | (1ULL << 14),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .intr_type = GPIO_INTR_ANYEDGE,
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(GPIO_NUM_11, count_edge, (void *)&cs_edges));
    ESP_ERROR_CHECK(gpio_isr_handler_add(GPIO_NUM_14, count_edge, (void *)&sck_edges));
    ESP_ERROR_CHECK(gpio_isr_handler_add(GPIO_NUM_12, count_edge, (void *)&mosi_edges));

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        ESP_LOGI("PINS", "total edges: CS=%u SCK=%u MOSI=%u",
                 (unsigned)cs_edges, (unsigned)sck_edges, (unsigned)mosi_edges);
    }
}
