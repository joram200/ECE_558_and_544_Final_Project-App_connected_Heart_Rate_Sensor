/**
 * @file    ds_mqtt_parsing.c
 * @brief   Application MQTT logic: parses commands/status messages and publishes BPM.
 *
 * Message formats (JSON):
 * - command topic:  {"run": true|false}  starts/stops the measurement session
 * - status topic:   {"bpm": n}           heart rate published by a board
 *
 * Publishing only happens while a session is running. Values are smoothed with an
 * 8-sample rolling average (getAvgBPM()).
 *
 * @author  Nhat Nguyen
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */
#include "freertos/FreeRTOS.h"
#include "mqtt_client.h"
#include "esp_log.h"
#include "esp_event.h"
#include "esp_check.h"
#include <string.h>
#include <stdint.h>
#include "cJSON.h"
#include "ds_ssd1306.h"
#include "ds_mqtt.h"
#include "ds_spi_p.h"

/** @brief Largest accepted payload, including the terminator. */
#define PAYLOAD_BUFFER_SIZE 1024u
/** @brief Same value as in ds_mqtt.h (redefinition is identical, so no conflict). */
#define TOPIC_BUFFER_SIZE 64u

/**
 * @brief Logs @p msg, frees the local cJSON `root` and returns ESP_FAIL if @p condition holds.
 *        Needs `root` and `TAG` in scope.
 */
#define ERR_HANDLE(condition, msg) do{\
    if(condition){\
        ESP_LOGE(TAG, "%s", msg);\
        cJSON_Delete(root);\
        return ESP_FAIL;}\
    } while (false)

/** @brief State of the 8-sample rolling BPM average. */
typedef struct {
    uint8_t history [8];
    uint8_t idx; 
    uint32_t rollingSum;
    uint8_t initCount; 
} bpm_avg_t; 
/** @brief Rolling average state shared by getAvgBPM() and the publish functions. */
static bpm_avg_t bpm = {0};

/** @brief Log tag for this module. */
static const char *TAG = "MQTT_PARSE";
/** @brief If true, every received message is answered with an ack/error on the status topic. */
static bool RESPOND_ON_RX = false;
/** @brief Session state set by {"run": bool} on the command topic; gates publishing. */
static bool SESSION_RUNNING = false;
/** @brief Last BPM received on the status topic (see mqtt_get_bpm()). */
static uint8_t g_heart_rate; 

/* NUL-terminated copies of the last message; the MQTT event data is not terminated. */
static char sPayload[PAYLOAD_BUFFER_SIZE];
static char sTopic[TOPIC_BUFFER_SIZE];

static esp_err_t mqtt_app_publish_response (const esp_mqtt_event_handle_t event, uint32_t msg_id, esp_err_t err);
static esp_err_t mqtt_app_parse_payload (char * string);
static esp_err_t mqtt_app_parse_bpm (char * string);
static esp_err_t json_get_int(const cJSON *root, const char *key, uint8_t *out);
static esp_err_t json_get_bool(const cJSON *root, const char *key, bool *out);


//public functions (also declared in ds_mqtt_parsing.h, which this file does not include)
void onEventData_Handle(const esp_mqtt_event_handle_t event);
esp_err_t onSPINotifyPublish (void); 
uint8_t mqtt_get_bpm(void);
esp_err_t mqtt_publish_bpm (uint8_t BPM_reading);
uint8_t getAvgBPM (uint8_t newData);

/* ------------------------------------------------------------------------- */
/*  Public functions (ds_mqtt_parsing.h order)                                */
/* ------------------------------------------------------------------------- */

void onEventData_Handle(const esp_mqtt_event_handle_t event) {

    bool is_cmd = ( event->topic_len == strlen(mqtt.topic.cmd) && 
        memcmp(event->topic, mqtt.topic.cmd, event->topic_len) == 0 );
    bool is_status = ( event->topic_len == strlen(mqtt.topic.status) && 
        memcmp(event->topic, mqtt.topic.status, event->topic_len) == 0 );

    if ( !is_cmd && !is_status) {
        return;
    }
    if (event->data_len >= PAYLOAD_BUFFER_SIZE) {
        ESP_LOGE(TAG, "payload too large (%d)", event->data_len);
        return;
    }
    esp_err_t err;
    memcpy(sPayload, event->data, event->data_len); // get the payload
    sPayload[event->data_len] = '\0';
    if (is_cmd) {
        memcpy(sTopic, event->topic, event->topic_len); // get the topic
        sTopic[event->topic_len] = '\0';
        ESP_LOGI(TAG, "Received [%s]: %s", sTopic, sPayload);
        err = mqtt_app_parse_payload(sPayload);   //parse payload
    }
    if (is_status) {
        ESP_LOGI(TAG, "Received status: %s", sPayload);
        err = mqtt_app_parse_bpm(sPayload);
    }

    if(RESPOND_ON_RX){
        err = mqtt_app_publish_response(event,0, err); //respond
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "publish response failed" );
        }
    }

}

/* Both publish paths below stop and reset the average when the session ends,
   so a new session does not start from stale values. */
esp_err_t onSPINotifyPublish (void){

    static bool session_last;
    bool running = SESSION_RUNNING; 
    if (!running){                      //do not publish while session is off.
        if  (session_last != running)
            bpm = (bpm_avg_t){0};        // clear averaging
        session_last = running;         
        return ESP_OK;            
    }
    session_last = running; 



    // Only the latest SPI value matters; 0 means "no reading" and is skipped.
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) return ESP_ERR_NO_MEM;

    uint8_t SPIval = 0;
    
    if((xQueueReceive(SPIpdev.rx_queue, &SPIval, 0) == pdTRUE) && (SPIval != 0)){  
        ESP_LOGI(TAG, "spi got  : %d BPM",SPIval);
        uint8_t avg = getAvgBPM(SPIval);
        ESP_LOGI(TAG, "mqtt pub : %d BPM",avg);

        cJSON_AddNumberToObject(root, "bpm", avg);
        char * payload =cJSON_PrintUnformatted(root) ;
        if (payload != NULL) {
            mqtt_publish(mqtt.topic.status, payload, 0, 0, 0);
            free(payload);
        }   
    }


    cJSON_Delete(root);
    return ESP_OK;
} 

uint8_t mqtt_get_bpm(void)
{
    return g_heart_rate;
}

esp_err_t mqtt_publish_bpm (uint8_t BPM_reading){
    
    static bool session_last;
    bool running = SESSION_RUNNING; 
    if (!running){   
        if  (session_last != running)
            bpm = (bpm_avg_t){0};
        session_last = running; 
        return ESP_OK;            
    }
    session_last = running; 


    cJSON *root = cJSON_CreateObject();
    if (root == NULL) return ESP_ERR_NO_MEM;

    cJSON_AddNumberToObject(root, "bpm", BPM_reading);
    

    char * payload =cJSON_PrintUnformatted(root) ;
    if (payload != NULL) {
        mqtt_publish(mqtt.topic.status, payload, 0, 0, 0);
        free(payload);
    }   
    
    cJSON_Delete(root);
    return ESP_OK;
} 

uint8_t getAvgBPM (uint8_t newData){
    
    // idx wraps naturally; "& 0x7" maps it onto the 8-entry ring.
    uint8_t idx = bpm.idx & 0x7; 

    bpm.rollingSum = bpm.rollingSum + newData - bpm.history[idx]; 
    bpm.history[idx] =  newData;
    bpm.idx++;

    bpm.initCount = (bpm.initCount <8)? bpm.initCount + 1 : 8;

    return (uint8_t) (bpm.rollingSum/bpm.initCount);
}

void c3_onConnected(esp_mqtt_event_handle_t event){
    ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
    esp_mqtt_client_subscribe(event->client, mqtt.topic.status, 1);
    //esp_mqtt_client_publish(event->client, mqtt.topic.status, "online", 0, 1, 1);

}

/* ------------------------------------------------------------------------- */
/*  Static functions                                                          */
/* ------------------------------------------------------------------------- */

/**
 * @brief  Parses a command payload: {"run": bool} sets SESSION_RUNNING.
 * @param[in] string  NUL-terminated JSON text.
 * @return ESP_OK, or ESP_FAIL if the JSON is invalid or "run" is missing/not a bool.
 */
static esp_err_t mqtt_app_parse_payload (char * string){
    cJSON *root = cJSON_Parse(string);
    if (root == NULL) {
        ESP_LOGE(TAG, "Incoming data from mqtt parse failed");
        return ESP_FAIL;
    }
    ERR_HANDLE(
        (json_get_bool(root,"run", &SESSION_RUNNING) != ESP_OK),
        "failed to capture run event");
    cJSON_Delete(root);
    return ESP_OK;
}

/**
 * @brief  Parses a status payload: {"bpm": n} sets g_heart_rate.
 * @param[in] string  NUL-terminated JSON text.
 * @return ESP_OK, or ESP_FAIL if the JSON is invalid or "bpm" is missing/not a number.
 */
static esp_err_t mqtt_app_parse_bpm (char * string){
    cJSON *root = cJSON_Parse(string);
    if (root == NULL) {
        ESP_LOGE(TAG, "Incoming data from mqtt parse failed");
        return ESP_FAIL;
    }
    ERR_HANDLE(
        (json_get_int(root,"bpm", &g_heart_rate) != ESP_OK),
        "failed to capture run event");
    cJSON_Delete(root);
    return ESP_OK;
}

/**
 * @brief  Reads a numeric field into a uint8_t (truncated, no range check).
 * @return ESP_OK, or ESP_FAIL if the field is missing or not a number.
 */
static esp_err_t json_get_int(const cJSON *root, const char *key, uint8_t *out)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(root, key);

    if (!cJSON_IsNumber(item)) {
        ESP_LOGE(TAG, "'%s' is missing or not a number", key);
        return ESP_FAIL;
    }

    *out = item->valueint;
    return ESP_OK;
}
/**
 * @brief  Reads a boolean field.
 * @return ESP_OK, or ESP_FAIL if the field is missing or not a bool.
 */
static esp_err_t json_get_bool(const cJSON *root, const char *key, bool *out)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(root, key);

    if (!cJSON_IsBool(item)) {
        ESP_LOGE(TAG, "'%s' is missing or not a bool", key);
        return ESP_FAIL;
    }

    *out = cJSON_IsTrue(item) ? true : false;
    return ESP_OK;
}

/**
 * @brief  Publishes an ack ({"command":"ack","ok":true}) or error reply on the status topic.
 *
 * Only used when RESPOND_ON_RX is true.
 *
 * @param[in] event   Event whose client is used to publish.
 * @param[in] msg_id  Id echoed in the reply.
 * @param[in] err     Result of handling the message.
 * @return ESP_OK if @p err was ESP_OK, ESP_FAIL otherwise, ESP_ERR_NO_MEM if the
 *         JSON object could not be created.
 */
static esp_err_t mqtt_app_publish_response (const esp_mqtt_event_handle_t event, uint32_t msg_id, esp_err_t err){
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) return ESP_ERR_NO_MEM;
    esp_err_t retval;
    cJSON_AddStringToObject(root, "target", "status");
    if (err == ESP_OK) {
        cJSON_AddStringToObject(root, "command", "ack");
        cJSON_AddBoolToObject(root, "ok", true);
        retval = ESP_OK;

    } else {
        cJSON_AddStringToObject(root, "command", "error");
        cJSON_AddBoolToObject(root, "ok", false);
        cJSON_AddStringToObject(root, "error", "err_map[err].name");
        retval = ESP_FAIL;
    }

    cJSON_AddNumberToObject(root, "msg_id", msg_id);
    char * parsed_msg =cJSON_PrintUnformatted(root) ;
    esp_mqtt_client_publish(event->client, mqtt.topic.status,parsed_msg, 0, 1, 0);

    free(parsed_msg);
    cJSON_Delete(root);
    return retval;
}
