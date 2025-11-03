// mqtt_manager.c
#include "mqtt_manager.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "esp_log.h"
#include "mqtt_client.h"
#include "esp_crt_bundle.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "mqtt_mgr";

#define TOPIC_MAX 160
#define STATE_BUF (8*1024)   // буфер под JSON состояния

static esp_mqtt_client_handle_t s_client = NULL;
static bool s_connected = false;

static char s_user_login[64];
static char s_server_id[64];

static char s_topic_commands[TOPIC_MAX];
static char s_topic_state[TOPIC_MAX];
static char s_topic_capability[TOPIC_MAX];

static mqtt_commands_handler_t s_on_commands = NULL;
static mqtt_state_provider_t s_state_provider = NULL;
static mqtt_capability_provider_t s_capability_provider = NULL;
static mqtt_connected_callback_t s_connected_callback = NULL;

static TaskHandle_t s_pub_task = NULL;

/* ---------- внутренние ---------- */

static void build_topics(void) {
    snprintf(s_topic_commands, sizeof(s_topic_commands), "rostclimat/%s/%s/command", s_user_login, s_server_id);
    snprintf(s_topic_state, sizeof(s_topic_state), "rostclimat/%s/%s/state", s_user_login, s_server_id);
    snprintf(s_topic_capability, sizeof(s_topic_capability), "rostclimat/%s/%s/capability", s_user_login, s_server_id);
    ESP_LOGI(TAG, "Topics: commands='%s', state='%s', capability='%s'", s_topic_commands, s_topic_state, s_topic_capability);
}

static void mqtt_event(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    (void)handler_args; (void)base;
    esp_mqtt_event_handle_t e = (esp_mqtt_event_handle_t)event_data;

    switch (event_id) {
    case MQTT_EVENT_CONNECTED:
        s_connected = true;
        ESP_LOGI(TAG, "Connected to broker");
        esp_mqtt_client_subscribe(s_client, s_topic_commands, 1);
        
        // Вызываем колбэк при подключении
        if (s_connected_callback) {
            s_connected_callback();
        }
        break;

    case MQTT_EVENT_DISCONNECTED:
        s_connected = false;
        ESP_LOGW(TAG, "Disconnected from broker");
        break;

    case MQTT_EVENT_DATA:
        if (e->topic && e->topic_len) {
            // Обработка команд
            if ((size_t)e->topic_len == strlen(s_topic_commands) &&
                memcmp(e->topic, s_topic_commands, e->topic_len) == 0)
            {
                ESP_LOGI(TAG, "COMMANDS received: %.*s", e->data_len, e->data);
                if (s_on_commands) s_on_commands(e->data, e->data_len);
            }
        }
        break;

    default:
        break;
    }
}

static void pub_task(void *arg)
{
    (void)arg;
    static char *buf = NULL;
    buf = (char*)malloc(STATE_BUF);
    if (!buf) {
        ESP_LOGE(TAG, "No mem for state buffer");
        vTaskDelete(NULL);
        return;
    }

    for (;;) {
        if (s_connected) {
            // Публикация state
            if (s_state_provider) {
                size_t n = s_state_provider(buf, STATE_BUF);
                if (n > 0 && n < STATE_BUF) {
                    int mid = esp_mqtt_client_publish(s_client, s_topic_state, buf, (int)n, 1, false);
                    if (mid >= 0) {
                        ESP_LOGI(TAG, "Published state (%d bytes), mid=%d", (int)n, mid);
                        ESP_LOGI(TAG, "STATE JSON: %.*s", (int)n, buf);
                    }
                }
            }
            
            // Публикация capability (раз в минуту)
            static uint32_t last_capability_ms = 0;
            uint32_t now_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
            if (s_capability_provider && (now_ms - last_capability_ms) >= 60000) {
                size_t n = s_capability_provider(buf, STATE_BUF);
                if (n > 0 && n < STATE_BUF) {
                    int mid = esp_mqtt_client_publish(s_client, s_topic_capability, buf, (int)n, 1, false);
                    if (mid >= 0) {
                        ESP_LOGI(TAG, "Published capability (%d bytes), mid=%d", (int)n, mid);
                        ESP_LOGI(TAG, "CAPABILITY JSON: %.*s", (int)n, buf);
                        last_capability_ms = now_ms;
                    }
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000)); // 1 Гц по умолчанию
    }
}

/* ---------- публичное API ---------- */

esp_err_t mqtt_mgr_start(const char *broker_uri,
                         const char *username,
                         const char *password,
                         const char *user_login,
                         const char *server_id)
{
    if (s_client) return ESP_OK;
    if (!broker_uri || !user_login || !server_id) return ESP_ERR_INVALID_ARG;

    strlcpy(s_user_login, user_login, sizeof(s_user_login));
    strlcpy(s_server_id,  server_id,  sizeof(s_server_id));
    build_topics();

    esp_mqtt_client_config_t cfg = {
        .broker = {
            .address.uri = broker_uri,
            .verification = {
                .crt_bundle_attach = esp_crt_bundle_attach, // TLS trust bundle
            },
        },
        .credentials = {
            .username = username,
            .authentication.password = password,
        },
        .network = {
            .disable_auto_reconnect = false,
            .reconnect_timeout_ms = 3000,
        },
        .session = {
            .keepalive = 30,
        },
        .task = {
            .priority = 5,
        },
    };

    s_client = esp_mqtt_client_init(&cfg);
    if (!s_client) return ESP_FAIL;

    esp_mqtt_client_register_event(s_client, ESP_EVENT_ANY_ID, mqtt_event, NULL);
    esp_err_t err = esp_mqtt_client_start(s_client);
    if (err != ESP_OK) return err;

    if (!s_pub_task) {
        xTaskCreate(pub_task, "mqtt_pub", 4096, NULL, 4, &s_pub_task);
    }
    return ESP_OK;
}

void mqtt_mgr_stop(void)
{
    if (s_pub_task) {
        vTaskDelete(s_pub_task);
        s_pub_task = NULL;
    }
    if (s_client) {
        esp_mqtt_client_stop(s_client);
        esp_mqtt_client_destroy(s_client);
        s_client = NULL;
    }
    s_connected = false;
}

void mqtt_mgr_set_commands_handler(mqtt_commands_handler_t handler)
{
    s_on_commands = handler;
}

void mqtt_mgr_set_capability_provider(mqtt_capability_provider_t provider)
{
    s_capability_provider = provider;
}

void mqtt_mgr_set_state_provider(mqtt_state_provider_t provider)
{
    s_state_provider = provider;
}

void mqtt_mgr_set_connected_callback(mqtt_connected_callback_t callback)
{
    s_connected_callback = callback;
}

esp_err_t mqtt_mgr_publish_now(void)
{
    if (!s_connected || !s_state_provider) return ESP_ERR_INVALID_STATE;
    static char *buf = NULL;
    if (!buf) buf = (char*)malloc(STATE_BUF);
    if (!buf) return ESP_ERR_NO_MEM;
    size_t n = s_state_provider(buf, STATE_BUF);
    if (n == 0 || n >= STATE_BUF) return ESP_ERR_INVALID_SIZE;
    int mid = esp_mqtt_client_publish(s_client, s_topic_state, buf, (int)n, 1, false);
    return (mid >= 0) ? ESP_OK : ESP_FAIL;
}

esp_err_t mqtt_mgr_publish_state_payload(const char *data, size_t len)
{
    if (!s_connected || !s_client || !data || len == 0) return ESP_ERR_INVALID_STATE;
    int mid = esp_mqtt_client_publish(s_client, s_topic_state, data, (int)len, 1, false);
    if (mid >= 0) {
        ESP_LOGI(TAG, "Published state (%u bytes), mid=%d", (unsigned)len, mid);
        ESP_LOGI(TAG, "STATE JSON: %s", data); // Используем %s вместо %.*s
        return ESP_OK;
    }
    return ESP_FAIL;
}

esp_err_t mqtt_mgr_publish_capability_payload(const char *data, size_t len)
{
    if (!s_connected || !s_client || !data || len == 0) return ESP_ERR_INVALID_STATE;
    
    // Проверяем, что строка null-terminated и длина соответствует
    if (strlen(data) != len) {
        ESP_LOGE(TAG, "Data length mismatch! Expected: %d, Actual: %d", (int)len, (int)strlen(data));
        return ESP_ERR_INVALID_ARG;
    }
    
    // Используем переданную длину
    int mid = esp_mqtt_client_publish(s_client, s_topic_capability, data, (int)len, 1, false);
    if (mid >= 0) {
        ESP_LOGI(TAG, "Published capability (%u bytes), mid=%d", (unsigned)len, mid);
        ESP_LOGI(TAG, "CAPABILITY JSON: %.100s...%.50s", data, &data[len-50]);
        return ESP_OK;
    }
    return ESP_FAIL;
}

bool mqtt_mgr_is_connected(void)
{
    return s_connected;
}

esp_err_t mqtt_mgr_publish(const char *topic, const char *data, size_t len, int qos, bool retain)
{
    if (!s_connected || !s_client || !topic || !data || len == 0) return ESP_ERR_INVALID_STATE;
    int mid = esp_mqtt_client_publish(s_client, topic, data, (int)len, qos, retain);
    if (mid >= 0) {
        ESP_LOGI(TAG, "Published to %s (%u bytes), mid=%d", topic, (unsigned)len, mid);
        return ESP_OK;
    }
    return ESP_FAIL;
}