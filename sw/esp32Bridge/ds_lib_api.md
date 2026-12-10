# Library API reference (`workspace/lib/`)

- Author: Nhat Nguyen
- Documentation written by Claude (Anthropic).
- Introduced/changed by: DOC-001
- Status: stable (ESP-IDF, FreeRTOS; targets ESP32-S3, ESP32-C3, ESP32)

This file documents only what each library header exposes. Static functions and the application code in `src/` and `include/` are not covered. Known bugs are listed in [`../todo.md`](../todo.md) as `DOC-001-B<n>`.

Typical start-up order: the I2C drivers first (`ssd1306_init()`, `max30102_start()`), so the display is ready to show the Wi-Fi values (SSID, broker) once connected; then `ds_wifi_init()`; then set `mqtt` and call `mqtt_app_start()`; finally `spi_p_init()` where SPI is used. Boards without a display (ESP32 bridge) start with `ds_wifi_init()`.

---

## _config

- Source: `workspace/lib/_config/ds_config.h`

Board configuration that every driver includes instead of hard-coding pins. It mirrors Zephyr: the per-target `#if CONFIG_IDF_TARGET_*` pin blocks are a DTS-like hardware description for each board, and the task-period and timeout `#define`s are Kconfig-like build options. Unknown targets fail with `#error "Unsupported target"`.

### Pin macros per target
| Macro | ESP32-S3 (observer) | ESP32-C3 (wearable) | ESP32 (FPGA bridge) |
|---|---|---|---|
| `GPIO_I2C_SCL` | `GPIO_NUM_9` | `GPIO_NUM_4` | `GPIO_NUM_NC` |
| `GPIO_I2C_SDA` | `GPIO_NUM_10` | `GPIO_NUM_3` | `GPIO_NUM_NC` |
| `SPI_PERIPHERAL_USED` | `SPI3_HOST` | `SPI2_HOST` | `SPI3_HOST` |
| `GPIO_SPI_CS` | `GPIO_NUM_11` | `GPIO_NUM_10` | `GPIO_NUM_5` |
| `GPIO_SPI_MOSI` | `GPIO_NUM_12` | `GPIO_NUM_7` | `GPIO_NUM_23` |
| `GPIO_SPI_MISO` | `GPIO_NUM_13` | `GPIO_NUM_2` | `GPIO_NUM_19` |
| `GPIO_SPI_CLK` | `GPIO_NUM_14` | `GPIO_NUM_6` | `GPIO_NUM_18` |
| `GPIO_GPIO` (SPI ready line) | `GPIO_NUM_15` | `GPIO_NUM_2` | `GPIO_NUM_32` |

Gotchas: on the C3, `GPIO_SPI_MISO` and `GPIO_GPIO` are both GPIO 2 (DOC-001-B3). On the ESP32, the I2C pins are not connected, so the I2C drivers are not meant to run there.

### Build options
| Macro | Value | Meaning |
|---|---|---|
| `SSD1306_TASK_WAVE_UPDATE_MS` | 1000 | Initial waveform redraw period (`g_oled.wave.speed_ms`), ms |
| `TASK_UPDATE_BMP_MS` | 1000 | Period of the app BPM update task, ms (name typo, DOC-001-B23) |
| `I2C_XFER_TIMEOUT_MS` | 100 | Timeout of one mutex-protected I2C transfer, ms |

---

## i2c

- Source: `workspace/lib/i2c/ds_i2c.{h,c}`

One shared I2C master bus (`I2C_NUM_0`, pins from `_config`, internal pull-ups, glitch filter 7) used by every I2C device driver. The transfer helpers hold a mutex so transfers from different tasks do not interleave.

### Types and globals
| Item | Description |
|---|---|
| `ds_i2c_t` | `bus_handle` (`i2c_master_bus_handle_t`): pass to `i2c_master_bus_add_device()`. `mutex` (`SemaphoreHandle_t`): serializes bus access. `isInitialized` (`bool`): set once init has completed. |
| `extern ds_i2c_t i2c` | The shared bus instance. |

### Functions
| Signature | Purpose | Returns / errors |
|---|---|---|
| `esp_err_t i2c_master_init(void)` | Creates the mutex and the master bus. Later calls do nothing. | Always `ESP_OK`. Bus creation errors abort (`ESP_ERROR_CHECK`), and a failed mutex creation trips `configASSERT`. |
| `esp_err_t i2c_mutex_transmit(i2c_master_dev_handle_t dev_handle, const uint8_t *data, size_t len)` | Writes `len` bytes to the device while holding the mutex. | Result of `i2c_master_transmit()` (timeout `I2C_XFER_TIMEOUT_MS`). |
| `esp_err_t i2c_mutex_transmit_receive(i2c_master_dev_handle_t dev_handle, const uint8_t *tx, size_t tx_len, uint8_t *rx, size_t rx_len)` | Writes `tx`, then reads `rx_len` bytes in one transfer (repeated start), for example a register read. | Result of `i2c_master_transmit_receive()` (same timeout). |

Usage notes:
- Call `i2c_master_init()` before adding a device. The SSD1306 and MAX30102 drivers call it themselves.
- The first call is not thread-safe (DOC-001-B28), so make it from one task.
- Hold `i2c.mutex` around `i2c_master_bus_add_device()`. The helpers do not cover that call.
- The helpers wait for the mutex forever (`portMAX_DELAY`).

```c
i2c_master_init();
xSemaphoreTake(i2c.mutex, portMAX_DELAY);
i2c_master_bus_add_device(i2c.bus_handle, &cfg, &dev);
xSemaphoreGive(i2c.mutex);
i2c_mutex_transmit_receive(dev, &reg, 1, buf, n);
```

---

## max30102

- Source: `workspace/lib/max30102/ds_max30102.{h,c}`
- The driver code was written entirely by Claude (Anthropic).

Minimal MAX30102 heart-rate driver on the shared I2C bus (address `0x57`, 400 kHz). A background task polls the FIFO every 40 ms (100 Hz IR samples), runs a simple beat detector and keeps the average of the last 4 beat-to-beat intervals. For demos only, not for medical use.

### Functions
| Signature | Purpose | Returns / errors |
|---|---|---|
| `esp_err_t max30102_start(void)` | Initializes the I2C bus if needed and adds the sensor. Then it checks the part ID (`0x15`), resets and configures the sensor (100 Hz, 18-bit, red and IR LEDs at about 7 mA), and starts the sampling task (stack 3072, priority 5). | `ESP_OK`. `ESP_ERR_NOT_FOUND` on a wrong part ID. `ESP_ERR_NO_MEM` if the task cannot be created. Otherwise the I2C error. |
| `uint8_t max30102_get_bpm(void)` | Returns the latest averaged heart rate. | BPM, or 0 when there is no finger (IR < 50000), the sensor is settling (first 1 s), the pulse is lost, or fewer than 4 beats have been seen. |

Usage notes:
- Call `max30102_start()` once.
- `max30102_get_bpm()` is a non-blocking read of a value that the task updates, so any task can call it.
- The detected range is about 30 to 200 BPM.
- If reading the FIFO pointers fails, the value is set to 0 until the next poll.

```c
ESP_ERROR_CHECK(max30102_start());
uint8_t bpm = max30102_get_bpm();   // 0 = no reading yet
```

---

## mqtt

- Source: `workspace/lib/mqtt/ds_mqtt.{h,c}`

MQTT client wrapper (ESP-MQTT). It loads the broker and topics from the embedded `network_config.json` and dispatches events through a replaceable callback table. It can also run a task that publishes on each task notification, for example after each SPI transaction.

### Macros
| Macro | Value | Meaning |
|---|---|---|
| `TOPIC_BUFFER_SIZE` | `64u` | Size of each topic buffer, including the NUL terminator. |
| `BROKER_BUFFER_SIZE` | `64u` | Size of the broker URI buffer, including the NUL terminator. |

### Types and globals
| Item | Description |
|---|---|
| `mqtt_event_handler_t` | Callbacks `onConnected`, `onDisconnected`, `onEventData`, `onError`, each `void (*)(esp_mqtt_event_handle_t)`. A NULL entry is skipped. |
| `mqtt_topics_t` | `cmd[64]`: command topic, subscribed to by the default connect callback. `status[64]`: status topic, used for the Last Will, "online" and data. |
| `ds_mqtt_t` | `onNotifyPublish` (`esp_err_t (*)(void)`): optional publish hook. `notify` (`TaskHandle_t *`): where the notify task handle is stored. `handle` (`mqtt_event_handler_t`). `topic` (`mqtt_topics_t`). `broker[64]`: broker URI. |
| `extern ds_mqtt_t mqtt` | Module state shared with the application. |
| `extern char TOPIC_CMD[]`, `TOPIC_STATUS[]` | Leftover declarations that are not defined anywhere. Do not use them; use `mqtt.topic.*` (DOC-001-B9). |

### Functions
| Signature | Purpose | Returns / errors |
|---|---|---|
| `esp_err_t mqtt_app_start(void)` | Loads `broker` (if `wifi.isRemote`) or `local_broker`, plus `cmdTopic` and `statusTopic`, truncating to the buffer sizes. Sets a retained QoS 1 Last Will "offline" on the status topic, registers the event handler, and starts the client. If `onNotifyPublish` and `notify` are both set, it also creates the `publish_notify` task (stack 4096, priority 5) and writes its handle to `*mqtt.notify`. | `ESP_FAIL` if the JSON is invalid or a field is missing, or if the client cannot be created. Otherwise the result of `esp_mqtt_client_start()`. A failed event registration aborts. |
| `esp_err_t mqtt_publish(const char *topic, const char *data, int len, int qos, int retain)` | Publishes through the module's client. `len == 0` means `strlen(data)`. It can block on the network, so do not call it from an ISR. | `ESP_OK` (the call was accepted; this does not confirm delivery). `ESP_ERR_INVALID_STATE` before `mqtt_app_start()`. `ESP_ERR_INVALID_ARG` if `topic` is NULL, or `data` is NULL while `len > 0`. `ESP_FAIL` if the client rejects the message. |

Default callbacks:
- `onConnected` subscribes to `topic.cmd` (QoS 1) and publishes a retained "online" message on `topic.status`.
- `onDisconnected`, `onEventData` and `onError` only log.

Usage notes and gotchas:
- Set the callbacks and the notify hook in `mqtt` **before** `mqtt_app_start()`. Assigning `mqtt = (ds_mqtt_t){...}` after the start would wipe the loaded broker and topics.
- Only the `onConnected` default is installed today. The other three stay NULL unless you set them (DOC-001-B2).
- Call `mqtt_app_start()` after `ds_wifi_init()`. It needs an IP address, and it reads `wifi.isRemote` to choose the broker.
- If the notify task is pointed at `SPIpdev.onSPINotify`, call `mqtt_app_start()` before `spi_p_init()`.
- The `topic` and `data` of a received event are not NUL-terminated. Use `topic_len` and `data_len`.

```c
ESP_ERROR_CHECK(ds_wifi_init());
mqtt = (ds_mqtt_t){
    .handle.onEventData = my_on_data,
    .notify = &SPIpdev.onSPINotify,
    .onNotifyPublish = my_publish,
};
ESP_ERROR_CHECK(mqtt_app_start());
mqtt_publish(mqtt.topic.status, "{\"bpm\":72}", 0, 0, 0);
```

---

## spi_peripheral

- Source: `workspace/lib/spi_peripheral/ds_spi_p.{h,c}`

SPI slave driver for an external master such as the FPGA. It uses SPI mode 2 (CPOL=1, CPHA=0), no DMA, and the host and pins from `_config`. Each transaction is **8 bits**: one byte in each direction. The ready GPIO (`GPIO_GPIO`) is high while a transaction is queued, and the master should wait for it before clocking.

### Types and globals
| Item | Description |
|---|---|
| `spi_file_handle_t` | `rx_queue` (`QueueHandle_t`, `uint8_t` items, length 1): latest valid received byte, overwritten each time. Use `xQueuePeek()` to read it without consuming it, or `xQueueReceive()` to consume it. `tx_queue` (`QueueHandle_t`, `uint8_t` items, length 10): bytes to send, written with `xQueueSend()`. `onSPINotify` (`TaskHandle_t`): optional task to notify after each valid transaction, or NULL. |
| `extern spi_file_handle_t SPIpdev` | Shared instance. |

### Functions
| Signature | Purpose | Returns / errors |
|---|---|---|
| `esp_err_t spi_p_init(void)` | Configures the ready GPIO and pull-ups on MOSI, CLK and CS, then initializes the SPI slave. It creates both queues and starts the SPI task (stack 4096, priority 5). Call once. | `ESP_OK`. `ESP_ERR_NO_MEM` if a queue or the task cannot be created. Otherwise the error from `gpio_config()` or `spi_slave_initialize()`. Resources are not released on failure. |

Usage notes and gotchas:
- Each transaction sends one byte from `tx_queue`, taken when it is queued, or 0 if the queue is empty. Bytes are not retried if a transaction fails.
- A transaction that is not exactly 8 bits is dropped with `ESP_ERR_INVALID_SIZE` (logged), and nothing is notified.
- Set `SPIpdev.onSPINotify` before `spi_p_init()`, either directly or through `mqtt.notify`. It may be notified before `spi_p_init()` returns.
- The task is created before the queues are checked (DOC-001-B10).

```c
ESP_ERROR_CHECK(spi_p_init());
uint8_t v;
if (xQueuePeek(SPIpdev.rx_queue, &v, 0) == pdTRUE) { /* latest byte */ }
uint8_t out = 0x42;
xQueueSend(SPIpdev.tx_queue, &out, 0);
```

---

## ssd1306

- Source: `workspace/lib/ssd1306/ds_ssd1306.{h,c}`

Driver for a 128x64 SSD1306 OLED on the shared I2C bus (address `0x3C`). It provides text output with the 5x7 Adafruit GFX font in 8-pixel cells (16 characters x 8 lines) and a scrolling waveform view. The display task created by `ssd1306_init()` shows the view selected in `g_oled.taskSel`.

### Types and globals
| Item | Description |
|---|---|
| `ssd1306_taskSel_t` | `PRINT`: shows `g_oled.string` when the task is notified. `WAVEFORM`: scrolling plot of `wave.level` plus an "mm:ss.t HR=nnn" line. |
| `ssd1306_handles_t` | `notify` (`TaskHandle_t`): the display task, set by `ssd1306_init()`. |
| `ssd1306_cfg_t` | `i2c_clock_rate` (`uint32_t`, Hz). A value of 0 or outside 1 kHz to 400 kHz selects 100 kHz. Set it before init. `handle` (`ssd1306_handles_t`). |
| `ssd1306_waveform_t` | `level` (`_Atomic uint8_t`): the value plotted, clamped to `max`. `max` (`uint8_t`): full scale. `speed_ms` (`uint32_t`): redraw period. |
| `ssd1306_t` | `taskSel`, `cfg`, `wave`, `string` (`char *`, NUL-terminated text for `PRINT`). |
| `extern ssd1306_t g_oled` | Display state shared with the application. |

### Functions
| Signature | Purpose | Returns / errors |
|---|---|---|
| `esp_err_t ssd1306_init(void)` | Sets defaults (`level` 50, `max` 255, `speed_ms` = `SSD1306_TASK_WAVE_UPDATE_MS`, `taskSel` = `WAVEFORM`). Then it initializes the I2C bus if needed, adds the device, sends the init sequence, shows a start-up message, and creates the display task. | `ESP_OK`, or the I2C error from bus init, adding the device, or the first transfers. |
| `void ssd1306_print(char *s)` | Clears the screen and draws `s`, wrapping over 8 lines (at most 128 characters). NULL is ignored. | None. Aborts (`ESP_ERROR_CHECK`) if the I2C transfer fails. |
| `void ssd1306_print_line(char *string, uint8_t page)` | Redraws only line `page` (0 to 7, 0 = top) with up to 16 characters. Other `page` values are ignored. | None. Aborts if the I2C transfer fails. `string` must not be NULL. |

Usage notes and gotchas:
- Call the print functions only after `ssd1306_init()` has returned `ESP_OK`. Otherwise the transfer uses an invalid device handle and aborts (DOC-001-B4).
- `ssd1306_init()` overwrites `taskSel` and `wave`, so change them after init.
- After changing `taskSel` or `string`, wake the task with `xTaskNotifyGive(g_oled.cfg.handle.notify)`.
- Only characters 0 to 127 are safe (DOC-001-B11).
- Keep `wave.max` greater than 0 (DOC-001-B13).
- The header uses `uint8_t` and `esp_err_t` without including their headers (DOC-001-B8).

```c
ESP_ERROR_CHECK(ssd1306_init());
g_oled.wave.level = bpm;                  // WAVEFORM view picks it up
g_oled.string = "hello";
g_oled.taskSel = PRINT;
xTaskNotifyGive(g_oled.cfg.handle.notify);
```

---

## wifi

- Source: `workspace/lib/wifi/ds_wifi.{h,c}`

Wi-Fi station setup. It tries each network in the embedded `network_config.json` (`{"networks":[{"ssid":..., "password":...}]}`) in order, with WPA2-PSK as the minimum, and blocks until one provides an IP address.

### Macros, types and globals
| Item | Description |
|---|---|
| `DS_WIFI_IP_STR_LEN` | `16`. Longest dotted IPv4 string plus terminator. Currently unused (DOC-001-B24). |
| `ds_wifi_t` | `ip[16]`: station IPv4 address, written on each new IP. `ssid[32]`: connected SSID. `isRemote` (`bool`): false if the first list entry connected, true if a later one did. MQTT then uses `broker` instead of `local_broker`. |
| `extern ds_wifi_t wifi` | Station state. Read-only outside the module. Fields are valid after `ds_wifi_init()` returns `ESP_OK` and are not cleared when the connection drops. |

### Functions
| Signature | Purpose | Returns / errors |
|---|---|---|
| `esp_err_t ds_wifi_init(void)` | Initializes NVS (erasing it if needed), netif, the default event loop and the Wi-Fi driver in station mode. Then it cycles through the network list (15 s timeout per network, 2 s pause between rounds) until one connects. After a drop, it reconnects to the same network automatically. On the C3, it caps TX power at 8.5 dBm. | `ESP_OK` once connected. `ESP_ERR_NO_MEM` if the event group cannot be created. The error from `esp_wifi_set_mode()` or `esp_wifi_start()` if those fail. Other setup failures abort. |

Usage notes:
- Call it once, before `mqtt_app_start()`. It creates the default event loop and the station netif, so do not create them elsewhere.
- It never returns while no listed network is reachable, or while the JSON is invalid (the failure is logged each round).

```c
ESP_ERROR_CHECK(ds_wifi_init());
ESP_LOGI("app", "on %s, ip %s", wifi.ssid, wifi.ip);
```
