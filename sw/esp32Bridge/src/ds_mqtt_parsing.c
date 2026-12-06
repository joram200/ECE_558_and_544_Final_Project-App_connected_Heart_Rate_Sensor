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


#define PAYLOAD_BUFFER_SIZE 1024u
#define TOPIC_BUFFER_SIZE 64u

#define ERR_HANDLE(condition, msg) do{\
    if(condition){\
        ESP_LOGE(TAG, "%s", msg);\
        cJSON_Delete(root);\
        return ESP_FAIL;}\
    } while (false)

typedef struct {
    uint8_t history [8];
    uint8_t idx; 
    uint32_t rollingSum;
    uint8_t initCount; 
} bpm_avg_t; 
static bpm_avg_t bpm = {0};


static const char *TAG = "MQTT_PARSE";
static bool RESPOND_ON_RX = false;
static bool SESSION_RUNNING = false;
static uint32_t g_heart_rate; 

static char sPayload[PAYLOAD_BUFFER_SIZE];
static char sTopic[TOPIC_BUFFER_SIZE];

static esp_err_t mqtt_app_publish_response (const esp_mqtt_event_handle_t event, uint32_t msg_id, esp_err_t err);
static esp_err_t mqtt_app_parse_payload (char * string);
static esp_err_t json_get_int(const cJSON *root, const char *key, uint32_t *out);
static esp_err_t json_get_bool(const cJSON *root, const char *key, bool *out);
static uint8_t getAvgBPM (uint8_t newData);

//public functions
void onEventData_Handle(const esp_mqtt_event_handle_t event);
esp_err_t onSPINotifyPublish (void); 
uint8_t mqtt_get_bpm(void);
esp_err_t mqtt_publish_bpm (uint8_t BPM_reading);


void onEventData_Handle(const esp_mqtt_event_handle_t event) {

    if (event->topic_len != strlen(TOPIC_CMD) ||
        memcmp(event->topic, TOPIC_CMD, event->topic_len) != 0) {
        return;
    }
    if (event->data_len >= PAYLOAD_BUFFER_SIZE) {
        ESP_LOGE(TAG, "payload too large (%d)", event->data_len);
        return;
    }

    memcpy(sPayload, event->data, event->data_len); // get the payload
    memcpy(sTopic, event->topic, event->topic_len); // get the topic
    sPayload[event->data_len] = '\0';
    sTopic[event->topic_len] = '\0';
    ESP_LOGI(TAG, "Received [%s]: %s", sTopic, sPayload);

    esp_err_t err = mqtt_app_parse_payload(sPayload);   //parse payload

    if(RESPOND_ON_RX){
        err = mqtt_app_publish_response(event,0, err); //respond
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "publish response failed" );
        }
    }

}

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
    esp_mqtt_client_publish(event->client, TOPIC_STATUS,parsed_msg, 0, 1, 0);

    free(parsed_msg);
    cJSON_Delete(root);
    return retval;
}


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


static esp_err_t json_get_int(const cJSON *root, const char *key, uint32_t *out)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(root, key);

    if (!cJSON_IsNumber(item)) {
        ESP_LOGE(TAG, "'%s' is missing or not a number", key);
        return ESP_FAIL;
    }

    *out = item->valueint;
    return ESP_OK;
}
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

static uint8_t getAvgBPM (uint8_t newData){
    
    uint8_t idx = bpm.idx & 0x7; 

    bpm.rollingSum = bpm.rollingSum + newData - bpm.history[idx]; 
    bpm.history[idx] =  newData;
    bpm.idx++;

    bpm.initCount = (bpm.initCount <8)? bpm.initCount + 1 : 8;

    return (uint8_t) (bpm.rollingSum/bpm.initCount);
}

esp_err_t onSPINotifyPublish (void){

    if (!SESSION_RUNNING){      //do not publish while session is off.
        bpm = (bpm_avg_t){0};       // clear averaging
        return ESP_OK;          //spi hardware doesnt trigger when invalid detection
    }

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
            mqtt_publish(TOPIC_STATUS, payload, 0, 0, 0);
            free(payload);
        }   
    }


    cJSON_Delete(root);
    return ESP_OK;
} 


uint8_t mqtt_get_bpm(void)
{
    uint8_t value  = (g_heart_rate > 255)? 255 : g_heart_rate;
    return value;
}


esp_err_t mqtt_publish_bpm (uint8_t BPM_reading){
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) return ESP_ERR_NO_MEM;

    cJSON_AddNumberToObject(root, "bpm", BPM_reading);

    char * payload =cJSON_PrintUnformatted(root) ;
    mqtt_publish(TOPIC_STATUS, payload, 0, 0, 0);

    free(payload);
    cJSON_Delete(root);
    return ESP_OK;
} 