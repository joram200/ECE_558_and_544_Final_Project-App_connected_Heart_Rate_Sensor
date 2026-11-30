/**
 * @file    ds_mqtt.h
 * @brief   Public interface of the MQTT client module.
 *
 * Starts the MQTT client and exposes a table of event callbacks (s_mqttHandle) so other
 * modules can replace the default handlers, for example to parse incoming commands.
 *
 * @author Nhat Nguyen
 */

#ifndef DS_MQTT_H
#define DS_MQTT_H

#include "esp_err.h"
#include "mqtt_client.h"

/**
 * @brief Table of MQTT event callbacks.
 *
 * The event handler calls these on the matching event. A NULL entry is skipped, so
 * a single callback can be replaced (or removed) without touching the others.
 */
typedef struct {
    /** Called when the client connects to the broker. */
    void (*onConnected)     (esp_mqtt_event_handle_t event);
    /** Called when the client loses or closes the connection. */
    void (*onDisconnected)  (esp_mqtt_event_handle_t event);
    /** Called when a message arrives on a subscribed topic. */
    void (*onEventData)     (esp_mqtt_event_handle_t event);
    /** Called when the client reports an error. */
    void (*onError)         (esp_mqtt_event_handle_t event);
}mqtt_event_handler_t;


/**
 * @brief Active callback table.
 *
 * Filled with the default callbacks by mqtt_app_start(). To replace a handler, assign it
 * after mqtt_app_start() has been called, e.g. `s_mqttHandle.onEventData = my_handler;`.
 */
extern mqtt_event_handler_t g_mqttHandle;


/**
 * @brief  Creates and starts the MQTT client.
 *
 * Installs the default callbacks, loads the broker and topics from the embedded
 * network_config.json, sets up a retained Last Will of "offline" on the status topic
 * and starts the client. On connect it subscribes to the command topic and publishes a
 * retained "online" message. Call once Wi-Fi has an IP address.
 *
 * @return
 *   - the error from loading the configuration, if it could not be loaded
 *   - ESP_FAIL  if the client could not be created
 *   - otherwise the result of esp_mqtt_client_start()
 */
esp_err_t mqtt_app_start(void);

extern char TOPIC_CMD [];
extern char TOPIC_STATUS [];
#endif // DS_MQTT_H