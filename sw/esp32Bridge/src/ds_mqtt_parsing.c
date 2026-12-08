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
static uint8_t g_heart_rate; 

static char sPayload[PAYLOAD_BUFFER_SIZE];
static char sTopic[TOPIC_BUFFER_SIZE];

static esp_err_t mqtt_app_publish_response (const esp_mqtt_event_handle_t event, uint32_t msg_id, esp_err_t err);
static esp_err_t mqtt_app_parse_payload (char * string);
static esp_err_t mqtt_app_parse_bpm (char * string);
static esp_err_t json_get_int(const cJSON *root, const char *key, uint8_t *out);
static esp_err_t json_get_bool(const cJSON *root, const char *key, bool *out);


//public functions
void onEventData_Handle(const esp_mqtt_event_handle_t event);
esp_err_t onSPINotifyPublish (void); 
uint8_t mqtt_get_bpm(void);
esp_err_t mqtt_publish_bpm (uint8_t BPM_reading);
uint8_t getAvgBPM (uint8_t newData);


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
        err = mqtt_app_parse_bpm(sPayload);
    }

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
    esp_mqtt_client_publish(event->client, mqtt.topic.status,parsed_msg, 0, 1, 0);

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

uint8_t getAvgBPM (uint8_t newData){
    
    uint8_t idx = bpm.idx & 0x7; 

    bpm.rollingSum = bpm.rollingSum + newData - bpm.history[idx]; 
    bpm.history[idx] =  newData;
    bpm.idx++;

    bpm.initCount = (bpm.initCount <8)? bpm.initCount + 1 : 8;

    return (uint8_t) (bpm.rollingSum/bpm.initCount);
}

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


void c3_onConnected(esp_mqtt_event_handle_t event){
    ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
    esp_mqtt_client_subscribe(event->client, mqtt.topic.cmd, 1);
    esp_mqtt_client_publish(event->client, mqtt.topic.status, "online", 0, 1, 1);
    esp_mqtt_client_subscribe(event->client, mqtt.topic.status, 1);
}