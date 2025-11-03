// internal_device.c - Climate Emulator
#include "internal_device.h"
#include "device_json_builder.h"
#include "mqtt_manager.h"
#include "app_nvs.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "cJSON.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "driver/gpio.h"

#if __has_include("internal_profile.h")
#  include "internal_profile.h"
#endif

#ifndef INTDEV_ENABLE
#define INTDEV_ENABLE 0
#endif
#ifndef INTDEV_DEVICE_ID
#define INTDEV_DEVICE_ID "int-device-01"
#endif
#ifndef INTDEV_FW_VERSION
#define INTDEV_FW_VERSION "intdev-1.0.0"
#endif
#ifndef INTDEV_STATE_PERIOD_MS
#define INTDEV_STATE_PERIOD_MS 3000
#endif

static const char *TAG = "intdev";

/* =========================
 *  Объявления функций
 * ========================= */

static void send_command_ack(const char *command_id, const char *status, const char *error_msg);
static const char* internal_dev_user_login(void);
static const char* internal_dev_server_id(void);

// Конфигурация светодиода
#define LED_GPIO 15  // Попробуем GPIO 8 (альтернативный пин для ESP32-S2)
#define LED_BLINK_DURATION_MS 200  // Увеличиваем длительность для лучшей видимости

#if INTDEV_ENABLE

/* =========================
 *  Глобальное состояние
 * ========================= */
static struct {
    device_state_t  state;
    device_target_t target;
    TaskHandle_t    task;
    uint32_t        heartbeatCounter;  // 0-999
} G;

/* =========================
 *  Управление светодиодом
 * ========================= */

static void led_init(void) {
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << LED_GPIO),
        .pull_down_en = 0,
        .pull_up_en = 0,
    };
    gpio_config(&io_conf);
    gpio_set_level(LED_GPIO, 0); // Выключить светодиод (активен на HIGH)
}

static void led_blink_once(void) {
    gpio_set_level(LED_GPIO, 1); // Включить светодиод
    vTaskDelay(pdMS_TO_TICKS(LED_BLINK_DURATION_MS));
    gpio_set_level(LED_GPIO, 0); // Выключить светодиод
    vTaskDelay(pdMS_TO_TICKS(LED_BLINK_DURATION_MS));
}

static void led_blink_three_times(void) {
    for (int i = 0; i < 3; i++) {
        gpio_set_level(LED_GPIO, 1); // Включить светодиод
        vTaskDelay(pdMS_TO_TICKS(LED_BLINK_DURATION_MS));
        gpio_set_level(LED_GPIO, 0); // Выключить светодиод
        vTaskDelay(pdMS_TO_TICKS(LED_BLINK_DURATION_MS));
    }
}

/* =========================
 *  Вспомогательные функции
 * ========================= */

static inline double clamp(double val, double min_val, double max_val) {
    if (val < min_val) return min_val;
    if (val > max_val) return max_val;
    return val;
}

static inline double approach(double current, double target, double rate, double dt_sec) {
    double delta = target - current;
    double step = rate * dt_sec;
    
    if (fabs(delta) < step) {
        return target;
    }
    
    return current + (delta > 0 ? step : -step);
}

/* =========================
 *  Логика эмуляции климата
 * ========================= */

static void update_temperature(double dt_sec) {
    if (!IS_VALID(G.target.targetTemp)) {
        return;
    }
    
    double current = G.state.temp;
    double target = G.target.targetTemp;
    
    double new_temp = approach(current, target, CLIMAT_TEMP_CHANGE_RATE, dt_sec);
    SET_VALID_DOUBLE(G.state.temp, new_temp);
}

static void update_humidity(double dt_sec) {
    if (!IS_VALID(G.target.targetHum)) {
        return;
    }
    
    double current = G.state.hum;
    double target = G.target.targetHum;
    
    double new_hum = approach(current, target, CLIMAT_HUM_CHANGE_RATE, dt_sec);
    SET_VALID_DOUBLE(G.state.hum, new_hum);
}

static void update_co2_and_ventilation(double dt_sec) {
    double current_co2 = G.state.co2Ppm;
    double vent_power = G.state.ventilation;
    
    // === АВТОМАТИЧЕСКИЙ РЕЖИМ ===
    if (G.state.isVentAuto && IS_VALID(G.target.targetCo2Ppm)) {
        double target_co2 = G.target.targetCo2Ppm;
        double co2_error = current_co2 - target_co2;
        
        // П-регулятор: 0.2% вентиляции на 1 ppm превышения
        double k_p = 0.2;
        double needed_vent = co2_error * k_p;
        needed_vent = clamp(needed_vent, CLIMAT_VENT_MIN, CLIMAT_VENT_MAX);
        
        vent_power = approach(vent_power, needed_vent, 5.0, dt_sec);
        SET_VALID_DOUBLE(G.state.ventilation, vent_power);
    }
    // === РУЧНОЙ РЕЖИМ ===
    else if (!G.state.isVentAuto && IS_VALID(G.target.targetVentilation)) {
        double target_vent = G.target.targetVentilation;
        vent_power = approach(vent_power, target_vent, 5.0, dt_sec);
        SET_VALID_DOUBLE(G.state.ventilation, vent_power);
    }
    
    // === ОБНОВЛЕНИЕ CO2 ===
    double co2_rise = CLIMAT_CO2_BASE_RISE * dt_sec;
    double new_co2 = current_co2 + co2_rise;
    
    if (vent_power > 0) {
        double vent_effect = (CLIMAT_CO2_AMBIENT - current_co2) * 
                             (vent_power / 100.0) * 
                             CLIMAT_CO2_VENT_EFFICIENCY * dt_sec;
        new_co2 += vent_effect;
    }
    
    new_co2 = clamp(new_co2, CLIMAT_CO2_AMBIENT, CLIMAT_CO2_MAX);
    SET_VALID_DOUBLE(G.state.co2Ppm, new_co2);
}

/* =========================
 *  Публикация в MQTT
 * ========================= */

static void publish_state(void) {
    if (!mqtt_mgr_is_connected()) return;
    
    static char buf[2048];  // Увеличиваем размер буфера
    size_t n = build_device_state_json(INTDEV_DEVICE_ID, &G.state, buf, sizeof(buf));
    if (n > 0) {
        mqtt_mgr_publish_state_payload(buf, n);
        ESP_LOGI(TAG, "State: temp=%.1f hum=%.1f co2=%.0f vent=%.1f auto=%d",
                 G.state.temp, G.state.hum, G.state.co2Ppm, 
                 G.state.ventilation, G.state.isVentAuto);
        
        // Мигаем светодиодом один раз при отправке STATE
        led_blink_once();
    }
}

static void publish_capability(void) {
    if (!mqtt_mgr_is_connected()) {
        ESP_LOGW(TAG, "MQTT not connected, skipping capability publish");
        return;
    }
    
    static char buf[2048];
    memset(buf, 0, sizeof(buf)); // Полная очистка буфера
    
    size_t n = build_device_capability_json(INTDEV_DEVICE_ID, &G.target, buf, sizeof(buf));
    if (n > 0 && n < sizeof(buf)) {
        // Проверяем, что JSON корректно сформирован
        ESP_LOGI(TAG, "Capability JSON length: %d bytes", (int)n);
        ESP_LOGI(TAG, "Capability JSON preview: %.100s", buf);
        ESP_LOGI(TAG, "JSON ends with: %.10s", &buf[n-10]); // Последние 10 символов
        
        if (buf[0] == '{' && buf[n-1] == '}' && strlen(buf) == n) {
            esp_err_t result = mqtt_mgr_publish_capability_payload(buf, n);
            if (result == ESP_OK) {
                ESP_LOGI(TAG, "Capability published for device: %s", INTDEV_DEVICE_ID);
                led_blink_once();
            } else {
                ESP_LOGE(TAG, "Failed to publish capability: %d", result);
            }
        } else {
            ESP_LOGE(TAG, "Invalid JSON format! Starts with: %c, ends with: %c, len: %d vs %d", 
                    buf[0], buf[n-1], (int)strlen(buf), (int)n);
            ESP_LOG_BUFFER_HEXDUMP(TAG, buf, n + 50, ESP_LOG_ERROR); // Показываем hexdump
        }
    } else {
        ESP_LOGE(TAG, "Failed to build capability JSON: n=%d, buf_size=%d", (int)n, (int)sizeof(buf));
    }
}

/* Колбэк при подключении к MQTT */
static void on_mqtt_connected(void) {
    ESP_LOGI(TAG, "MQTT connected, publishing capability");
    publish_capability();
}

/* =========================
 *  Обработка входящих target
 * ========================= */

void internal_dev_on_mqtt_commands(const char *json, size_t len) {
    if (!json || !len) return;
    
    cJSON *root = cJSON_ParseWithLength(json, len);
    if (!root) {
        ESP_LOGW(TAG, "Failed to parse commands JSON");
        return;
    }
    
    // Проверка deviceId
    const cJSON *jDev = cJSON_GetObjectItem(root, "deviceId");
    if (cJSON_IsString(jDev) && jDev->valuestring) {
        if (strcmp(jDev->valuestring, INTDEV_DEVICE_ID) != 0) {
            cJSON_Delete(root);
            return;
        }
    }
    
    ESP_LOGI(TAG, "Received commands for device: %s", INTDEV_DEVICE_ID);
    
    // Извлекаем commandId для подтверждения
    const cJSON *jCommandId = cJSON_GetObjectItem(root, "commandId");
    const char *command_id = NULL;
    if (cJSON_IsString(jCommandId) && jCommandId->valuestring) {
        command_id = jCommandId->valuestring;
        ESP_LOGI(TAG, "Command ID: %s", command_id);
    }
    
    bool command_applied = true;
    const char *error_msg = NULL;
    
    // === ТЕМПЕРАТУРА ===
    const cJSON *jTargetTemp = cJSON_GetObjectItem(root, "tempTarget");
    if (cJSON_IsNumber(jTargetTemp)) {
        double val = clamp(jTargetTemp->valuedouble, CLIMAT_TEMP_MIN, CLIMAT_TEMP_MAX);
        SET_VALID_DOUBLE(G.target.targetTemp, val);
        ESP_LOGI(TAG, "tempTarget = %.1f", val);
    }
    
    // === ВЛАЖНОСТЬ ===
    const cJSON *jTargetHum = cJSON_GetObjectItem(root, "humTarget");
    if (cJSON_IsNumber(jTargetHum)) {
        double val = clamp(jTargetHum->valuedouble, CLIMAT_HUM_MIN, CLIMAT_HUM_MAX);
        SET_VALID_DOUBLE(G.target.targetHum, val);
        ESP_LOGI(TAG, "humTarget = %.1f", val);
    }
    
    // === CO2 ===
    const cJSON *jTargetCo2 = cJSON_GetObjectItem(root, "co2PpmTarget");
    if (cJSON_IsNumber(jTargetCo2)) {
        double val = clamp(jTargetCo2->valuedouble, CLIMAT_CO2_MIN, CLIMAT_CO2_MAX);
        SET_VALID_DOUBLE(G.target.targetCo2Ppm, val);
        ESP_LOGI(TAG, "co2PpmTarget = %.0f", val);
    }
    
    // === ВЕНТИЛЯЦИЯ (ручной режим) ===
    const cJSON *jTargetVent = cJSON_GetObjectItem(root, "ventilationTarget");
    if (cJSON_IsNumber(jTargetVent)) {
        double val = clamp(jTargetVent->valuedouble, CLIMAT_VENT_MIN, CLIMAT_VENT_MAX);
        SET_VALID_DOUBLE(G.target.targetVentilation, val);
        ESP_LOGI(TAG, "ventilationTarget = %.1f", val);
    }
    
    // === ВКЛЮЧЕНИЕ/ВЫКЛЮЧЕНИЕ ===
    const cJSON *jTargetIsOn = cJSON_GetObjectItem(root, "isOnTarget");
    if (cJSON_IsBool(jTargetIsOn)) {
        bool val = cJSON_IsTrue(jTargetIsOn);
        SET_VALID_BOOL(G.target.targetIsOn, val);
        G.state.isOn = val;
        ESP_LOGI(TAG, "isOnTarget = %s", val ? "true" : "false");
    }
    
    // === АВТОМАТИЧЕСКАЯ ВЕНТИЛЯЦИЯ ===
    const cJSON *jTargetIsVentAuto = cJSON_GetObjectItem(root, "isVentAutoTarget");
    if (cJSON_IsBool(jTargetIsVentAuto)) {
        bool val = cJSON_IsTrue(jTargetIsVentAuto);
        SET_VALID_BOOL(G.target.targetIsVentAuto, val);
        SET_VALID_BOOL(G.state.isVentAuto, val);
        ESP_LOGI(TAG, "isVentAutoTarget = %s", val ? "true" : "false");
    }
    
    // Публикуем обновленные state
    publish_state();
    
    // Мигаем светодиодом три раза при получении команд
    led_blink_three_times();
    
    // Отправляем подтверждение команды
    if (command_applied) {
        send_command_ack(command_id, "applied", NULL);
    } else {
        send_command_ack(command_id, "error", error_msg);
    }
    
    cJSON_Delete(root);
}

/* =========================
 *  Отправка подтверждения команды
 * ========================= */

static void send_command_ack(const char *command_id, const char *status, const char *error_msg) {
    cJSON *ack = cJSON_CreateObject();
    if (!ack) return;
    
    cJSON_AddStringToObject(ack, "deviceId", INTDEV_DEVICE_ID);
    if (command_id) {
        cJSON_AddStringToObject(ack, "commandId", command_id);
    }
    cJSON_AddStringToObject(ack, "status", status);
    if (error_msg) {
        cJSON_AddStringToObject(ack, "errorMessage", error_msg);
    }
    cJSON_AddNumberToObject(ack, "timestamp", (double)(esp_timer_get_time() / 1000)); // Timestamp в миллисекундах
    
    char *json_str = cJSON_PrintUnformatted(ack);
    if (json_str) {
        // Публикуем в топик подтверждений
        char topic[128];
        snprintf(topic, sizeof(topic), "rostclimat/%s/%s/command/ack", 
                 internal_dev_user_login(), internal_dev_server_id());
        
        esp_err_t ret = mqtt_mgr_publish(topic, json_str, strlen(json_str), 1, false);
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "Command ACK sent: %s -> %s", command_id ? command_id : "unknown", status);
        } else {
            ESP_LOGW(TAG, "Failed to send command ACK: %d", ret);
        }
        
        free(json_str);
    }
    
    cJSON_Delete(ack);
}

/* =========================
 *  Вспомогательные функции
 * ========================= */

static const char* internal_dev_user_login(void) {
    static char user_login[64] = {0};
    if (user_login[0] == '\0') {
        app_nvs_load_user_login(user_login, sizeof(user_login));
        if (user_login[0] == '\0') {
            strlcpy(user_login, "default", sizeof(user_login));
        }
    }
    return user_login;
}

static const char* internal_dev_server_id(void) {
    static char server_id[64] = {0};
    if (server_id[0] == '\0') {
        app_nvs_load_server_id(server_id, sizeof(server_id));
        if (server_id[0] == '\0') {
            strlcpy(server_id, "unknown", sizeof(server_id));
        }
    }
    return server_id;
}

/* =========================
 *  Основная задача
 * ========================= */

static void intdev_task(void *arg) {
    (void)arg;
    ESP_LOGI(TAG, "Climate emulator started: deviceId=%s", INTDEV_DEVICE_ID);
    
    uint32_t last_update_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    uint32_t last_publish_ms = last_update_ms;
    
    for (;;) {
        uint32_t now_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
        
        // === ОБНОВЛЕНИЕ ЭМУЛЯЦИИ ===
        if ((int32_t)(now_ms - last_update_ms) >= INTDEV_UPDATE_PERIOD_MS) {
            double dt_sec = (double)INTDEV_UPDATE_PERIOD_MS / 1000.0;
            
            if (G.state.isOn) {
                update_temperature(dt_sec);
                update_humidity(dt_sec);
                update_co2_and_ventilation(dt_sec);
                    } else {
                SET_VALID_DOUBLE(G.state.ventilation, 0.0);
            }
            
            last_update_ms = now_ms;
        }
        
        // === ПУБЛИКАЦИЯ STATE ===
        if ((int32_t)(now_ms - last_publish_ms) >= INTDEV_STATE_PERIOD_MS) {
            G.heartbeatCounter = (G.heartbeatCounter + 1) % 1000;
            G.state.heartbeatNonce = G.heartbeatCounter;
            G.state.seq++;
            
            publish_state();
            last_publish_ms = now_ms;
        }
        
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/* =========================
 *  Публичное API
 * ========================= */

void internal_dev_init(void) {
    memset(&G, 0, sizeof(G));
    
    // Инициализируем светодиод
    led_init();
    
    // Тестовое мигание для проверки работы светодиода
    ESP_LOGI(TAG, "Testing LED on GPIO %d", LED_GPIO);
    for (int i = 0; i < 5; i++) {
        gpio_set_level(LED_GPIO, 1); // Включить
        vTaskDelay(pdMS_TO_TICKS(100));
        gpio_set_level(LED_GPIO, 0); // Выключить
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    ESP_LOGI(TAG, "LED test completed");
    
    // === ИНИЦИАЛИЗАЦИЯ STATE ===
    G.state.isOn = true;
    SET_VALID_BOOL(G.state.isVentAuto, false);
    
    SET_VALID_DOUBLE(G.state.temp, CLIMAT_INIT_TEMP);
    SET_VALID_DOUBLE(G.state.hum, CLIMAT_INIT_HUM);
    SET_VALID_DOUBLE(G.state.co2Ppm, CLIMAT_INIT_CO2);
    SET_VALID_DOUBLE(G.state.ventilation, 0.0);
    
    G.state.seq = 1;
    G.heartbeatCounter = 0;
    G.state.heartbeatNonce = 0;
    
    // Устанавливаем тип устройства
    SET_VALID_STRING(G.state.type, "none");
    
    // === ИНИЦИАЛИЗАЦИЯ TARGET ===
    SET_VALID_DOUBLE(G.target.targetTemp, CLIMAT_TEMP_DEFAULT);
    SET_VALID_DOUBLE(G.target.targetTempMin, CLIMAT_TEMP_MIN);
    SET_VALID_DOUBLE(G.target.targetTempMax, CLIMAT_TEMP_MAX);
    SET_VALID_DOUBLE(G.target.targetTempStep, CLIMAT_TEMP_STEP);
    
    SET_VALID_DOUBLE(G.target.targetHum, CLIMAT_HUM_DEFAULT);
    SET_VALID_DOUBLE(G.target.targetHumMin, CLIMAT_HUM_MIN);
    SET_VALID_DOUBLE(G.target.targetHumMax, CLIMAT_HUM_MAX);
    SET_VALID_DOUBLE(G.target.targetHumStep, CLIMAT_HUM_STEP);
    
    SET_VALID_DOUBLE(G.target.targetCo2Ppm, CLIMAT_CO2_DEFAULT);
    SET_VALID_DOUBLE(G.target.targetCo2PpmMin, CLIMAT_CO2_MIN);
    SET_VALID_DOUBLE(G.target.targetCo2PpmMax, CLIMAT_CO2_MAX);
    SET_VALID_DOUBLE(G.target.targetCo2PpmStep, CLIMAT_CO2_STEP);
    
    SET_VALID_DOUBLE(G.target.targetVentilation, CLIMAT_VENT_DEFAULT);
    SET_VALID_DOUBLE(G.target.targetVentilationMin, CLIMAT_VENT_MIN);
    SET_VALID_DOUBLE(G.target.targetVentilationMax, CLIMAT_VENT_MAX);
    SET_VALID_DOUBLE(G.target.targetVentilationStep, CLIMAT_VENT_STEP);
    
    SET_VALID_BOOL(G.target.targetIsOn, true);
    SET_VALID_BOOL(G.target.targetIsVentAuto, true);
    
    ESP_LOGI(TAG, "Climate emulator initialized");
}

void internal_dev_start(void) {
    if (G.task) return;
    
    if (xTaskCreate(intdev_task, "intdev", 4096, NULL, 4, &G.task) != pdPASS) {
        ESP_LOGE(TAG, "Failed to start intdev task");
        G.task = NULL;
    }
}

bool internal_dev_is_enabled(void) { 
    return true; 
}

const char* internal_dev_id(void) { 
    return INTDEV_DEVICE_ID; 
}

void internal_dev_publish_now(void) {
    publish_state();
    publish_capability();
}

void (*internal_dev_get_mqtt_connected_callback(void))(void) {
    return on_mqtt_connected;
}

#else  // INTDEV_ENABLE == 0

void internal_dev_init(void) {}
void internal_dev_start(void) {}
bool internal_dev_is_enabled(void) { return false; }
const char* internal_dev_id(void) { return ""; }
void internal_dev_on_mqtt_commands(const char *json, size_t len) { (void)json; (void)len; }
void internal_dev_publish_now(void) {}
void (*internal_dev_get_mqtt_connected_callback(void))(void) { return NULL; }

#endif  // INTDEV_ENABLE