/**
 * @file    ds_max30102.c
 * @brief   Minimal MAX30102 heart-rate driver for ESP-IDF (i2c_master API).
 *
 * A task polls the sensor FIFO every 40 ms, feeds the IR samples (100 Hz) to a small
 * beat detector and stores the averaged BPM for max30102_get_bpm().
 *
 * Static functions are defined above the public ones because this file has no
 * static prototypes and each function must be defined before its first use.
 *
 * @author  Claude (Anthropic). Code written entirely by Claude.
 * @note    Comments by Claude (Anthropic).
 */
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "ds_i2c.h"          /* global i2c.bus_handle and i2c.mutex */
#include "ds_max30102.h"

/* Sensor I2C address and register map (MAX30102 datasheet). */
#define MAX30102_ADDR    0x57
#define REG_FIFO_WR      0x04
#define REG_OVF          0x05
#define REG_FIFO_RD      0x06
#define REG_FIFO_DATA    0x07
#define REG_FIFO_CFG     0x08
#define REG_MODE         0x09
#define REG_SPO2_CFG     0x0A
#define REG_LED_RED      0x0C
#define REG_LED_IR       0x0D
#define REG_PART_ID      0xFF

/* Beat detector tuning; must match the sample rate set in REG_SPO2_CFG. */
#define SAMPLE_HZ        100
#define FINGER_MIN_IR    50000      /* below this, assume no finger */
#define MIN_BEAT_GAP     30         /* samples: 200 bpm max */
#define MAX_BEAT_GAP     200        /* samples: 30 bpm min */
#define SETTLE_SAMPLES   100        /* ignore the first second of contact */

/** @brief Beat detector state (filters, adaptive threshold, last 4 beat gaps). */
typedef struct {
    float dc, ac, peak;
    int since_beat, settle, count, idx;
    int gaps[4];
    bool above;
} beat_t;

/** @brief Log tag for this module. */
static const char *TAG = "max30102";
/** @brief Sensor handle on the shared I2C bus, set by max30102_start(). */
static i2c_master_dev_handle_t dev;
/** @brief Latest BPM; written by the sampling task, read by max30102_get_bpm(). */
static volatile uint8_t latest_bpm;

/**
 * @brief  Feeds one IR sample; returns the averaged BPM, or 0 if not yet known.
 *
 * Tracks the DC baseline, extracts the pulse, detects rising edges against a
 * decaying peak threshold and averages the last 4 beat-to-beat gaps.
 */
static uint8_t beat_update(beat_t *b, uint32_t ir)
{
    if (ir < FINGER_MIN_IR) {
        *b = (beat_t){0};
        return 0;
    }
    if (b->dc == 0) b->dc = ir;

    b->dc += ((float)ir - b->dc) / 64;              /* slow baseline */
    b->ac += ((b->dc - (float)ir) - b->ac) / 4;     /* pulse, inverted and smoothed */

    if (b->settle < SETTLE_SAMPLES) {
        b->settle++;
        return 0;
    }

    b->peak *= 0.995f;                              /* adaptive threshold decays */
    if (b->ac > b->peak) b->peak = b->ac;
    if (b->since_beat <= MAX_BEAT_GAP) b->since_beat++;

    bool rising = !b->above && b->ac > 0.5f * b->peak && b->ac > 20;
    if (b->ac < 0) b->above = false;

    if (rising && b->since_beat >= MIN_BEAT_GAP) {
        b->above = true;
        if (b->since_beat <= MAX_BEAT_GAP) {
            b->gaps[b->idx] = b->since_beat;
            b->idx = (b->idx + 1) % 4;
            if (b->count < 4) b->count++;
        }
        b->since_beat = 0;
    }
    if (b->since_beat > MAX_BEAT_GAP) b->count = b->idx = 0;    /* lost the pulse */
    if (b->count < 4) return 0;

    /* BPM = 60 * SAMPLE_HZ / mean gap; "+ sum / 2" rounds to nearest. */
    int sum = b->gaps[0] + b->gaps[1] + b->gaps[2] + b->gaps[3];
    return (uint8_t)((60 * SAMPLE_HZ * 4 + sum / 2) / sum);
}

/** @brief Writes one sensor register. */
static esp_err_t reg_write(uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = { reg, val };
    return i2c_mutex_transmit(dev, buf, sizeof(buf));
}

/** @brief Reads @p len bytes starting at register @p reg. */
static esp_err_t reg_read(uint8_t reg, uint8_t *data, size_t len)
{
    return i2c_mutex_transmit_receive(dev, &reg, 1, data, len);
}

/**
 * @brief  Sampling task: drains the sensor FIFO and updates ::latest_bpm.
 *
 * Polling every 40 ms collects about 4 samples at 100 Hz, well inside the 32-entry FIFO.
 */
static void max30102_task(void *arg)
{
    beat_t beat = {0};

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(40));

        uint8_t ptr[3];                         /* write, overflow, read */
        if (reg_read(REG_FIFO_WR, ptr, sizeof(ptr)) != ESP_OK) {
            latest_bpm = 0;
            continue;
        }
        /* On overflow the FIFO is full; otherwise the pointer difference (mod 32). */
        int n = ptr[1] ? 32 : (ptr[0] - ptr[2]) & 0x1F;

        while (n-- > 0) {
            uint8_t s[6];                       /* 3 bytes red, 3 bytes IR */
            if (reg_read(REG_FIFO_DATA, s, sizeof(s)) != ESP_OK) break;
            uint32_t ir = (((uint32_t)s[3] << 16) | ((uint32_t)s[4] << 8) | s[5]) & 0x3FFFF;
            latest_bpm = beat_update(&beat, ir);
        }
    }
}

esp_err_t max30102_start(void)
{
    ESP_RETURN_ON_ERROR(i2c_master_init(), TAG, "i2c bus init failed");  /* no-op if done */

    i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MAX30102_ADDR,
        .scl_speed_hz = 400000,
    };
    /* Adding a device is not covered by the transfer helpers, so lock the bus here. */
    xSemaphoreTake(i2c.mutex, portMAX_DELAY);
    esp_err_t ret = i2c_master_bus_add_device(i2c.bus_handle, &cfg, &dev);
    xSemaphoreGive(i2c.mutex);
    ESP_RETURN_ON_ERROR(ret, TAG, "add device failed");

    uint8_t id = 0;
    ESP_RETURN_ON_ERROR(reg_read(REG_PART_ID, &id, 1), TAG, "sensor not responding");
    ESP_RETURN_ON_FALSE(id == 0x15, ESP_ERR_NOT_FOUND, TAG, "unexpected part ID 0x%02X", id);

    ESP_RETURN_ON_ERROR(reg_write(REG_MODE, 0x40), TAG, "reset failed");
    vTaskDelay(pdMS_TO_TICKS(50));

    static const uint8_t setup[][2] = {
        { REG_FIFO_CFG, 0x10 },     /* no averaging, FIFO rollover */
        { REG_SPO2_CFG, 0x27 },     /* 4096 nA range, 100 Hz, 18-bit */
        { REG_LED_RED,  0x24 },     /* about 7 mA */
        { REG_LED_IR,   0x24 },
        { REG_FIFO_WR,  0x00 },
        { REG_OVF,      0x00 },
        { REG_FIFO_RD,  0x00 },
        { REG_MODE,     0x03 },     /* red + IR */
    };
    for (size_t i = 0; i < sizeof(setup) / sizeof(setup[0]); i++) {
        ESP_RETURN_ON_ERROR(reg_write(setup[i][0], setup[i][1]), TAG, "config failed");
    }

    BaseType_t ok = xTaskCreate(max30102_task, "max30102", 3072, NULL, 5, NULL);
    return ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

uint8_t max30102_get_bpm(void)
{
    return latest_bpm;
}

