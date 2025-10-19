// mqtt_bridge.c
#include "mqtt_manager.h"
#include "esp_log.h"
#include "cJSON.h"
#include "espnow_manager.h"
#include <string.h>
#include "internal_device.h"

static const char *TAG = "mqtt_bridge";

/* ===== обработчик входящих команд из .../commands ===== */
static void on_mqtt_commands(const char *data, int len)
{
    ESP_LOGI(TAG, "MQTT /commands in: %.*s", len, data);
    cJSON *root = cJSON_ParseWithLength(data, len);
    if (!root) { ESP_LOGW(TAG, "bad JSON in /commands"); return; }

    const cJSON *j_id = cJSON_GetObjectItem(root, "deviceId");
    const char *devId = (cJSON_IsString(j_id) && j_id->valuestring) ? j_id->valuestring : NULL;

    // 👉 Копия до модификаций
    char devIdSafe[64] = {0};
    if (devId && *devId) strncpy(devIdSafe, devId, sizeof(devIdSafe)-1);

    // ====== Внутреннее устройство: если deviceId — наше, обрабатываем локально
    if (internal_dev_is_enabled() && devIdSafe[0] &&
        strcmp(devIdSafe, internal_dev_id()) == 0)
    {
        ESP_LOGI(TAG, "commands for INTERNAL deviceId=%s → handle locally", devIdSafe);
        internal_dev_on_mqtt_commands(data, (size_t)len);
        cJSON_Delete(root);
        return;
    }

    // ====== Иначе — это внешний спутник → превратим payload в set и шлём по espNOW
    // гарантируем t:"set"
    cJSON *jt = cJSON_GetObjectItem(root, "t");
    if (!cJSON_IsString(jt)) {
        cJSON_AddStringToObject(root, "t", "set");
    } else if (strcmp(jt->valuestring, "set") != 0) {
        cJSON_ReplaceItemInObject(root, "t", cJSON_CreateString("set"));
    }

    // deviceId удаляем из полезной нагрузки (адресуем по MAC)
    if (devIdSafe[0]) {
        cJSON_DeleteItemFromObjectCaseSensitive(root, "deviceId");
    }

    char *clean = cJSON_PrintUnformatted(root);

    esp_err_t se = ESP_OK;
    if (!devIdSafe[0]) {
        ESP_LOGW(TAG, "commands without deviceId → broadcast");
        se = espnow_mgr_send_set_json(NULL, clean ? clean : data, (size_t)(clean ? strlen(clean) : len));
    } else {
        ESP_LOGI(TAG, "forward commands to deviceId=%s (ESP-NOW)", devIdSafe);
        se = espnow_mgr_send_set_json(devIdSafe, clean ? clean : data, (size_t)(clean ? strlen(clean) : len));
    }
    ESP_LOGI(TAG, "espnow_mgr_send_set_json rc=%d", (int)se);

    if (clean) cJSON_free(clean);
    cJSON_Delete(root);
}

/* ===== колбэки ESPNOW ===== */
static void on_hello(const char *deviceId, const uint8_t mac[6])
{
    ESP_LOGI(TAG, "HELLO deviceId=%s mac=%02X:%02X:%02X:%02X:%02X:%02X",
             deviceId, mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
}

static void on_state_json(const char *deviceId, const char *json, int len)
{
    ESP_LOGI(TAG, "STATE from %s len=%d", deviceId ? deviceId : "(null)", len);
    ESP_LOGI(TAG, "STATE JSON: %.*s", len, json);

    // НИЧЕГО НЕ ПАРСИМ — пробрасываем как есть в MQTT /state
    esp_err_t pe = mqtt_mgr_publish_state_payload(json, (size_t)len);
    if (pe != ESP_OK) {
        ESP_LOGW(TAG, "MQTT publish(state) failed: %d", (int)pe);
    }
}

/* ===== публичные точки подключения ===== */
void mqtt_bridge_attach(void)
{
    mqtt_mgr_set_commands_handler(on_mqtt_commands);

    /* Оставляем push-only (спутники сами пушат /state, а internal_dev публикует напрямую) */
    mqtt_mgr_set_state_provider(NULL);

    espnow_mgr_set_callbacks(on_hello, on_state_json, NULL);
}
