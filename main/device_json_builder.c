// device_json_builder.c
#include "device_json_builder.h"
#include "cJSON.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>

/**
 * Сборка JSON для STATE
 */
size_t build_device_state_json(const char *deviceId, const device_state_t *state, char *buf, size_t cap) {
    if (!buf || cap < 128 || !deviceId || !state) return 0;

    cJSON *root = cJSON_CreateObject();
    if (!root) return 0;

    // Обязательные поля
    cJSON_AddStringToObject(root, "deviceId", deviceId);
    cJSON_AddBoolToObject(root, "isOn", state->isOn);

    // Опциональные boolean поля
    if (IS_VALID(state->isOpen)) {
        cJSON_AddBoolToObject(root, "isOpen", state->isOpen);
    }
    if (IS_VALID(state->isVentAuto)) {
        cJSON_AddBoolToObject(root, "isVentAuto", state->isVentAuto);
    }

    // Датчики - температура
    if (IS_VALID(state->temp)) {
        if (isnan(state->temp)) {
            cJSON_AddNullToObject(root, "temp");
        } else {
            char tbuf[24];
            snprintf(tbuf, sizeof(tbuf), "%.1f", state->temp);
            cJSON_AddRawToObject(root, "temp", tbuf);
        }
    }

    // Влажность
    if (IS_VALID(state->hum)) {
        if (isnan(state->hum)) {
            cJSON_AddNullToObject(root, "hum");
        } else {
            char hbuf[24];
            snprintf(hbuf, sizeof(hbuf), "%.1f", state->hum);
            cJSON_AddRawToObject(root, "hum", hbuf);
        }
    }

    // CO2
    if (IS_VALID(state->co2Ppm)) {
        if (isnan(state->co2Ppm)) {
            cJSON_AddNullToObject(root, "co2Ppm");
        } else {
            char cbuf[24];
            snprintf(cbuf, sizeof(cbuf), "%.0f", state->co2Ppm);
            cJSON_AddRawToObject(root, "co2Ppm", cbuf);
        }
    }

    // Давление
    if (IS_VALID(state->pressure)) {
        if (isnan(state->pressure)) {
            cJSON_AddNullToObject(root, "pressure");
        } else {
            cJSON_AddNumberToObject(root, "pressure", state->pressure);
        }
    }

    // Освещённость
    if (IS_VALID(state->ambientLight)) {
        if (isnan(state->ambientLight)) {
            cJSON_AddNullToObject(root, "ambientLight");
        } else {
            cJSON_AddNumberToObject(root, "ambientLight", state->ambientLight);
        }
    }

    // Вентиляция
    if (IS_VALID(state->ventilation)) {
        if (isnan(state->ventilation)) {
            cJSON_AddNullToObject(root, "ventilation");
        } else {
            char vbuf[24];
            snprintf(vbuf, sizeof(vbuf), "%.1f", state->ventilation);
            cJSON_AddRawToObject(root, "ventilation", vbuf);
        }
    }

    // Дистанция
    if (IS_VALID(state->distance)) {
        if (isnan(state->distance)) {
            cJSON_AddNullToObject(root, "distance");
        } else {
            cJSON_AddNumberToObject(root, "distance", state->distance);
        }
    }

    // Скорость км/ч
    if (IS_VALID(state->speedKmH)) {
        if (isnan(state->speedKmH)) {
            cJSON_AddNullToObject(root, "speedKmH");
        } else {
            cJSON_AddNumberToObject(root, "speedKmH", state->speedKmH);
        }
    }

    // Скорость м/с
    if (IS_VALID(state->speedMS)) {
        if (isnan(state->speedMS)) {
            cJSON_AddNullToObject(root, "speedMS");
        } else {
            cJSON_AddNumberToObject(root, "speedMS", state->speedMS);
        }
    }

    // Позиция X
    if (IS_VALID(state->posX)) {
        if (isnan(state->posX)) {
            cJSON_AddNullToObject(root, "posX");
        } else {
            cJSON_AddNumberToObject(root, "posX", state->posX);
        }
    }

    // Позиция Y
    if (IS_VALID(state->posY)) {
        if (isnan(state->posY)) {
            cJSON_AddNullToObject(root, "posY");
        } else {
            cJSON_AddNumberToObject(root, "posY", state->posY);
        }
    }

    // Позиция Z
    if (IS_VALID(state->posZ)) {
        if (isnan(state->posZ)) {
            cJSON_AddNullToObject(root, "posZ");
        } else {
            cJSON_AddNumberToObject(root, "posZ", state->posZ);
        }
    }

    // Батарея
    if (IS_VALID(state->batteryLevel)) {
        if (isnan(state->batteryLevel)) {
            cJSON_AddNullToObject(root, "batteryLevel");
        } else {
            cJSON_AddNumberToObject(root, "batteryLevel", state->batteryLevel);
        }
    }

    // Напряжение
    if (IS_VALID(state->voltage)) {
        if (isnan(state->voltage)) {
            cJSON_AddNullToObject(root, "voltage");
        } else {
            cJSON_AddNumberToObject(root, "voltage", state->voltage);
        }
    }

    // Сигнал
    if (IS_VALID(state->signalStrength)) {
        if (isnan(state->signalStrength)) {
            cJSON_AddNullToObject(root, "signalStrength");
        } else {
            cJSON_AddNumberToObject(root, "signalStrength", state->signalStrength);
        }
    }

    // PM2.5
    if (IS_VALID(state->pm2_5)) {
        if (isnan(state->pm2_5)) {
            cJSON_AddNullToObject(root, "pm2_5");
        } else {
            cJSON_AddNumberToObject(root, "pm2_5", state->pm2_5);
        }
    }

    // PM10
    if (IS_VALID(state->pm10)) {
        if (isnan(state->pm10)) {
            cJSON_AddNullToObject(root, "pm10");
        } else {
            cJSON_AddNumberToObject(root, "pm10", state->pm10);
        }
    }

    // TVOC
    if (IS_VALID(state->tvoc)) {
        if (isnan(state->tvoc)) {
            cJSON_AddNullToObject(root, "tvoc");
        } else {
            cJSON_AddNumberToObject(root, "tvoc", state->tvoc);
        }
    }

    // Уровень шума
    if (IS_VALID(state->noiseLevel)) {
        if (isnan(state->noiseLevel)) {
            cJSON_AddNullToObject(root, "noiseLevel");
        } else {
            cJSON_AddNumberToObject(root, "noiseLevel", state->noiseLevel);
        }
    }

    // Детекция движения
    if (IS_VALID(state->motionDetected)) {
        cJSON_AddBoolToObject(root, "motionDetected", state->motionDetected);
    }

    // Детекция дыма
    if (IS_VALID(state->smokeDetected)) {
        cJSON_AddBoolToObject(root, "smokeDetected", state->smokeDetected);
    }

    // Детекция протечки
    if (IS_VALID(state->leakDetected)) {
        cJSON_AddBoolToObject(root, "leakDetected", state->leakDetected);
    }

    // Режим
    if (IS_VALID(state->mode) && state->mode[0] != '\0') {
        cJSON_AddStringToObject(root, "mode", state->mode);
    }

    // Код ошибки
    if (IS_VALID(state->errorCode)) {
        cJSON_AddNumberToObject(root, "errorCode", (double)state->errorCode);
    }

    // Сообщение статуса
    if (IS_VALID(state->statusMessage) && state->statusMessage[0] != '\0') {
        cJSON_AddStringToObject(root, "statusMessage", state->statusMessage);
    }

    // Тип устройства
    if (IS_VALID(state->type) && state->type[0] != '\0') {
        cJSON_AddStringToObject(root, "type", state->type);
    }

    // Сериализация
    char *out = cJSON_PrintUnformatted(root);
    size_t n = 0;
    if (out) {
        size_t need = strlen(out);
        if (need + 1 <= cap) {
            memcpy(buf, out, need + 1);
            n = need;
        }
        cJSON_free(out);
    }
    cJSON_Delete(root);
    return n;
}

/**
 * Сборка JSON для EXTERNAL устройства из структуры state
 * Используется для устройств, которые передают данные не в JSON формате
 */
size_t build_external_device_state_json(const char *deviceId, const device_state_t *state, char *buf, size_t cap) {
    // Используем ту же функцию, что и для internal устройств
    return build_device_state_json(deviceId, state, buf, cap);
}

/**
 * Сборка JSON для EXTERNAL устройства из структуры target (constitution)
 * Используется для устройств, которые передают данные не в JSON формате
 */
size_t build_external_device_capability_json(const char *deviceId, const device_target_t *target, char *buf, size_t cap) {
    // Используем ту же функцию, что и для internal устройств
    return build_device_capability_json(deviceId, target, buf, cap);
}

/**
 * Сборка JSON для CAPABILITY (возможности устройства)
 * Формат должен соответствовать DeviceCapabilityMqttDto из backend
 */
size_t build_device_capability_json(const char *deviceId, const device_target_t *target, char *buf, size_t cap) {
    if (!buf || cap < 64 || !deviceId || !target) return 0;

    cJSON *root = cJSON_CreateObject();
    if (!root) return 0;

    // Обязательное поле
    cJSON_AddStringToObject(root, "deviceId", deviceId);

    // ========== ТЕМПЕРАТУРА ==========
    if (IS_VALID(target->targetTempMin)) {
        cJSON_AddNumberToObject(root, "tempMin", target->targetTempMin);
    }
    if (IS_VALID(target->targetTempMax)) {
        cJSON_AddNumberToObject(root, "tempMax", target->targetTempMax);
    }
    if (IS_VALID(target->targetTempStep)) {
        cJSON_AddNumberToObject(root, "tempStep", target->targetTempStep);
    }

    // ========== ВЛАЖНОСТЬ ==========
    if (IS_VALID(target->targetHumMin)) {
        cJSON_AddNumberToObject(root, "humMin", target->targetHumMin);
    }
    if (IS_VALID(target->targetHumMax)) {
        cJSON_AddNumberToObject(root, "humMax", target->targetHumMax);
    }
    if (IS_VALID(target->targetHumStep)) {
        cJSON_AddNumberToObject(root, "humStep", target->targetHumStep);
    }

    // ========== CO2 ==========
    if (IS_VALID(target->targetCo2PpmMin)) {
        cJSON_AddNumberToObject(root, "co2PpmMin", target->targetCo2PpmMin);
    }
    if (IS_VALID(target->targetCo2PpmMax)) {
        cJSON_AddNumberToObject(root, "co2PpmMax", target->targetCo2PpmMax);
    }
    if (IS_VALID(target->targetCo2PpmStep)) {
        cJSON_AddNumberToObject(root, "co2PpmStep", target->targetCo2PpmStep);
    }

    // ========== ДАВЛЕНИЕ ==========
    if (IS_VALID(target->targetPressureMin)) {
        cJSON_AddNumberToObject(root, "pressureMin", target->targetPressureMin);
    }
    if (IS_VALID(target->targetPressureMax)) {
        cJSON_AddNumberToObject(root, "pressureMax", target->targetPressureMax);
    }
    if (IS_VALID(target->targetPressureStep)) {
        cJSON_AddNumberToObject(root, "pressureStep", target->targetPressureStep);
    }

    // ========== ОСВЕЩЁННОСТЬ ==========
    if (IS_VALID(target->targetAmbientLightMin)) {
        cJSON_AddNumberToObject(root, "ambientLightMin", target->targetAmbientLightMin);
    }
    if (IS_VALID(target->targetAmbientLightMax)) {
        cJSON_AddNumberToObject(root, "ambientLightMax", target->targetAmbientLightMax);
    }
    if (IS_VALID(target->targetAmbientLightStep)) {
        cJSON_AddNumberToObject(root, "ambientLightStep", target->targetAmbientLightStep);
    }

    // ========== НАПРЯЖЕНИЕ ==========
    if (IS_VALID(target->targetVoltageMin)) {
        cJSON_AddNumberToObject(root, "voltageMin", target->targetVoltageMin);
    }
    if (IS_VALID(target->targetVoltageMax)) {
        cJSON_AddNumberToObject(root, "voltageMax", target->targetVoltageMax);
    }
    if (IS_VALID(target->targetVoltageStep)) {
        cJSON_AddNumberToObject(root, "voltageStep", target->targetVoltageStep);
    }

    // ========== ВЕНТИЛЯЦИЯ ==========
    if (IS_VALID(target->targetVentilationMin)) {
        cJSON_AddNumberToObject(root, "ventilationMin", target->targetVentilationMin);
    }
    if (IS_VALID(target->targetVentilationMax)) {
        cJSON_AddNumberToObject(root, "ventilationMax", target->targetVentilationMax);
    }
    if (IS_VALID(target->targetVentilationStep)) {
        cJSON_AddNumberToObject(root, "ventilationStep", target->targetVentilationStep);
    }

    // ========== ДИСТАНЦИЯ ==========
    if (IS_VALID(target->targetDistanceMin)) {
        cJSON_AddNumberToObject(root, "distanceMin", target->targetDistanceMin);
    }
    if (IS_VALID(target->targetDistanceMax)) {
        cJSON_AddNumberToObject(root, "distanceMax", target->targetDistanceMax);
    }
    if (IS_VALID(target->targetDistanceStep)) {
        cJSON_AddNumberToObject(root, "distanceStep", target->targetDistanceStep);
    }

    // ========== СКОРОСТЬ КМ/Ч ==========
    if (IS_VALID(target->targetSpeedKmHMin)) {
        cJSON_AddNumberToObject(root, "speedKmHMin", target->targetSpeedKmHMin);
    }
    if (IS_VALID(target->targetSpeedKmHMax)) {
        cJSON_AddNumberToObject(root, "speedKmHMax", target->targetSpeedKmHMax);
    }
    if (IS_VALID(target->targetSpeedKmHStep)) {
        cJSON_AddNumberToObject(root, "speedKmHStep", target->targetSpeedKmHStep);
    }

    // ========== СКОРОСТЬ М/С ==========
    if (IS_VALID(target->targetSpeedMSMin)) {
        cJSON_AddNumberToObject(root, "speedMSMin", target->targetSpeedMSMin);
    }
    if (IS_VALID(target->targetSpeedMSMax)) {
        cJSON_AddNumberToObject(root, "speedMSMax", target->targetSpeedMSMax);
    }
    if (IS_VALID(target->targetSpeedMSStep)) {
        cJSON_AddNumberToObject(root, "speedMSStep", target->targetSpeedMSStep);
    }

    // ========== ПОЗИЦИЯ X ==========
    if (IS_VALID(target->targetPosXMin)) {
        cJSON_AddNumberToObject(root, "posXMin", target->targetPosXMin);
    }
    if (IS_VALID(target->targetPosXMax)) {
        cJSON_AddNumberToObject(root, "posXMax", target->targetPosXMax);
    }
    if (IS_VALID(target->targetPosXStep)) {
        cJSON_AddNumberToObject(root, "posXStep", target->targetPosXStep);
    }

    // ========== ПОЗИЦИЯ Y ==========
    if (IS_VALID(target->targetPosYMin)) {
        cJSON_AddNumberToObject(root, "posYMin", target->targetPosYMin);
    }
    if (IS_VALID(target->targetPosYMax)) {
        cJSON_AddNumberToObject(root, "posYMax", target->targetPosYMax);
    }
    if (IS_VALID(target->targetPosYStep)) {
        cJSON_AddNumberToObject(root, "posYStep", target->targetPosYStep);
    }

    // ========== ПОЗИЦИЯ Z ==========
    if (IS_VALID(target->targetPosZMin)) {
        cJSON_AddNumberToObject(root, "posZMin", target->targetPosZMin);
    }
    if (IS_VALID(target->targetPosZMax)) {
        cJSON_AddNumberToObject(root, "posZMax", target->targetPosZMax);
    }
    if (IS_VALID(target->targetPosZStep)) {
        cJSON_AddNumberToObject(root, "posZStep", target->targetPosZStep);
    }

    // ========== БУЛЕВЫЕ ВОЗМОЖНОСТИ ==========
    if (IS_VALID(target->targetIsOn)) {
        cJSON_AddBoolToObject(root, "supportsOnOff", target->targetIsOn);
    }
    if (IS_VALID(target->targetIsOpen)) {
        cJSON_AddBoolToObject(root, "supportsOpenClose", target->targetIsOpen);
    }
    if (IS_VALID(target->targetIsVentAuto)) {
        cJSON_AddBoolToObject(root, "supportsVentAuto", target->targetIsVentAuto);
    }

    // ========== РЕЖИМЫ ==========
    if (IS_VALID(target->targetMode) && target->targetMode[0] != '\0') {
        cJSON_AddStringToObject(root, "defaultMode", target->targetMode);
    }
    
    // Поддерживаемые режимы (JSON массив)
    if (IS_VALID(target->supportedModes) && target->supportedModes[0] != '\0') {
        cJSON *modes_array = cJSON_Parse(target->supportedModes);
        if (modes_array && cJSON_IsArray(modes_array)) {
            cJSON_AddItemToObject(root, "supportedModes", modes_array);
        } else {
            // Если парсинг не удался, создаем массив по умолчанию
            cJSON *default_modes = cJSON_CreateArray();
            cJSON_AddItemToArray(default_modes, cJSON_CreateString("auto"));
            cJSON_AddItemToArray(default_modes, cJSON_CreateString("manual"));
            cJSON_AddItemToObject(root, "supportedModes", default_modes);
            if (modes_array) cJSON_Delete(modes_array);
        }
    }

    // Сериализация
    char *out = cJSON_PrintUnformatted(root);
    size_t n = 0;
    if (out) {
        size_t need = strlen(out);
        if (need + 1 <= cap) {
            memcpy(buf, out, need + 1);
            n = need;
        }
        cJSON_free(out);
    }
    cJSON_Delete(root);
    return n;
}

/**
 * Сборка JSON для TARGET (snapshot)
 */
size_t build_device_target_json(const char *deviceId, const device_target_t *target, char *buf, size_t cap) {
    if (!buf || cap < 64 || !deviceId || !target) return 0;

    cJSON *root = cJSON_CreateObject();
    if (!root) return 0;

    cJSON_AddStringToObject(root, "deviceId", deviceId);

    // ========== ТЕМПЕРАТУРА ==========
    if (IS_VALID(target->targetTemp)) {
        cJSON_AddNumberToObject(root, "targetTemp", target->targetTemp);
    }
    if (IS_VALID(target->targetTempMin)) {
        cJSON_AddNumberToObject(root, "targetTempMin", target->targetTempMin);
    }
    if (IS_VALID(target->targetTempMax)) {
        cJSON_AddNumberToObject(root, "targetTempMax", target->targetTempMax);
    }
    if (IS_VALID(target->targetTempStep)) {
        cJSON_AddNumberToObject(root, "targetTempStep", target->targetTempStep);
    }

    // ========== ВЛАЖНОСТЬ ==========
    if (IS_VALID(target->targetHum)) {
        cJSON_AddNumberToObject(root, "targetHum", target->targetHum);
    }
    if (IS_VALID(target->targetHumMin)) {
        cJSON_AddNumberToObject(root, "targetHumMin", target->targetHumMin);
    }
    if (IS_VALID(target->targetHumMax)) {
        cJSON_AddNumberToObject(root, "targetHumMax", target->targetHumMax);
    }
    if (IS_VALID(target->targetHumStep)) {
        cJSON_AddNumberToObject(root, "targetHumStep", target->targetHumStep);
    }

    // ========== CO2 ==========
    if (IS_VALID(target->targetCo2Ppm)) {
        cJSON_AddNumberToObject(root, "targetCo2Ppm", target->targetCo2Ppm);
    }
    if (IS_VALID(target->targetCo2PpmMin)) {
        cJSON_AddNumberToObject(root, "targetCo2PpmMin", target->targetCo2PpmMin);
    }
    if (IS_VALID(target->targetCo2PpmMax)) {
        cJSON_AddNumberToObject(root, "targetCo2PpmMax", target->targetCo2PpmMax);
    }
    if (IS_VALID(target->targetCo2PpmStep)) {
        cJSON_AddNumberToObject(root, "targetCo2PpmStep", target->targetCo2PpmStep);
    }

    // ========== ДАВЛЕНИЕ ==========
    if (IS_VALID(target->targetPressure)) {
        cJSON_AddNumberToObject(root, "targetPressure", target->targetPressure);
    }
    if (IS_VALID(target->targetPressureMin)) {
        cJSON_AddNumberToObject(root, "targetPressureMin", target->targetPressureMin);
    }
    if (IS_VALID(target->targetPressureMax)) {
        cJSON_AddNumberToObject(root, "targetPressureMax", target->targetPressureMax);
    }
    if (IS_VALID(target->targetPressureStep)) {
        cJSON_AddNumberToObject(root, "targetPressureStep", target->targetPressureStep);
    }

    // ========== ОСВЕЩЁННОСТЬ ==========
    if (IS_VALID(target->targetAmbientLight)) {
        cJSON_AddNumberToObject(root, "targetAmbientLight", target->targetAmbientLight);
    }
    if (IS_VALID(target->targetAmbientLightMin)) {
        cJSON_AddNumberToObject(root, "targetAmbientLightMin", target->targetAmbientLightMin);
    }
    if (IS_VALID(target->targetAmbientLightMax)) {
        cJSON_AddNumberToObject(root, "targetAmbientLightMax", target->targetAmbientLightMax);
    }
    if (IS_VALID(target->targetAmbientLightStep)) {
        cJSON_AddNumberToObject(root, "targetAmbientLightStep", target->targetAmbientLightStep);
    }

    // ========== НАПРЯЖЕНИЕ ==========
    if (IS_VALID(target->targetVoltage)) {
        cJSON_AddNumberToObject(root, "targetVoltage", target->targetVoltage);
    }
    if (IS_VALID(target->targetVoltageMin)) {
        cJSON_AddNumberToObject(root, "targetVoltageMin", target->targetVoltageMin);
    }
    if (IS_VALID(target->targetVoltageMax)) {
        cJSON_AddNumberToObject(root, "targetVoltageMax", target->targetVoltageMax);
    }
    if (IS_VALID(target->targetVoltageStep)) {
        cJSON_AddNumberToObject(root, "targetVoltageStep", target->targetVoltageStep);
    }

    // ========== ВЕНТИЛЯЦИЯ ==========
    if (IS_VALID(target->targetVentilation)) {
        cJSON_AddNumberToObject(root, "targetVentilation", target->targetVentilation);
    }
    if (IS_VALID(target->targetVentilationMin)) {
        cJSON_AddNumberToObject(root, "targetVentilationMin", target->targetVentilationMin);
    }
    if (IS_VALID(target->targetVentilationMax)) {
        cJSON_AddNumberToObject(root, "targetVentilationMax", target->targetVentilationMax);
    }
    if (IS_VALID(target->targetVentilationStep)) {
        cJSON_AddNumberToObject(root, "targetVentilationStep", target->targetVentilationStep);
    }

    // ========== ДИСТАНЦИЯ ==========
    if (IS_VALID(target->targetDistance)) {
        cJSON_AddNumberToObject(root, "targetDistance", target->targetDistance);
    }
    if (IS_VALID(target->targetDistanceMin)) {
        cJSON_AddNumberToObject(root, "targetDistanceMin", target->targetDistanceMin);
    }
    if (IS_VALID(target->targetDistanceMax)) {
        cJSON_AddNumberToObject(root, "targetDistanceMax", target->targetDistanceMax);
    }
    if (IS_VALID(target->targetDistanceStep)) {
        cJSON_AddNumberToObject(root, "targetDistanceStep", target->targetDistanceStep);
    }

    // ========== СКОРОСТЬ КМ/Ч ==========
    if (IS_VALID(target->targetSpeedKmH)) {
        cJSON_AddNumberToObject(root, "targetSpeedKmH", target->targetSpeedKmH);
    }
    if (IS_VALID(target->targetSpeedKmHMin)) {
        cJSON_AddNumberToObject(root, "targetSpeedKmHMin", target->targetSpeedKmHMin);
    }
    if (IS_VALID(target->targetSpeedKmHMax)) {
        cJSON_AddNumberToObject(root, "targetSpeedKmHMax", target->targetSpeedKmHMax);
    }
    if (IS_VALID(target->targetSpeedKmHStep)) {
        cJSON_AddNumberToObject(root, "targetSpeedKmHStep", target->targetSpeedKmHStep);
    }

    // ========== СКОРОСТЬ М/С ==========
    if (IS_VALID(target->targetSpeedMS)) {
        cJSON_AddNumberToObject(root, "targetSpeedMS", target->targetSpeedMS);
    }
    if (IS_VALID(target->targetSpeedMSMin)) {
        cJSON_AddNumberToObject(root, "targetSpeedMSMin", target->targetSpeedMSMin);
    }
    if (IS_VALID(target->targetSpeedMSMax)) {
        cJSON_AddNumberToObject(root, "targetSpeedMSMax", target->targetSpeedMSMax);
    }
    if (IS_VALID(target->targetSpeedMSStep)) {
        cJSON_AddNumberToObject(root, "targetSpeedMSStep", target->targetSpeedMSStep);
    }

    // ========== ПОЗИЦИЯ X ==========
    if (IS_VALID(target->targetPosX)) {
        cJSON_AddNumberToObject(root, "targetPosX", target->targetPosX);
    }
    if (IS_VALID(target->targetPosXMin)) {
        cJSON_AddNumberToObject(root, "targetPosXMin", target->targetPosXMin);
    }
    if (IS_VALID(target->targetPosXMax)) {
        cJSON_AddNumberToObject(root, "targetPosXMax", target->targetPosXMax);
    }
    if (IS_VALID(target->targetPosXStep)) {
        cJSON_AddNumberToObject(root, "targetPosXStep", target->targetPosXStep);
    }

    // ========== ПОЗИЦИЯ Y ==========
    if (IS_VALID(target->targetPosY)) {
        cJSON_AddNumberToObject(root, "targetPosY", target->targetPosY);
    }
    if (IS_VALID(target->targetPosYMin)) {
        cJSON_AddNumberToObject(root, "targetPosYMin", target->targetPosYMin);
    }
    if (IS_VALID(target->targetPosYMax)) {
        cJSON_AddNumberToObject(root, "targetPosYMax", target->targetPosYMax);
    }
    if (IS_VALID(target->targetPosYStep)) {
        cJSON_AddNumberToObject(root, "targetPosYStep", target->targetPosYStep);
    }

    // ========== ПОЗИЦИЯ Z ==========
    if (IS_VALID(target->targetPosZ)) {
        cJSON_AddNumberToObject(root, "targetPosZ", target->targetPosZ);
    }
    if (IS_VALID(target->targetPosZMin)) {
        cJSON_AddNumberToObject(root, "targetPosZMin", target->targetPosZMin);
    }
    if (IS_VALID(target->targetPosZMax)) {
        cJSON_AddNumberToObject(root, "targetPosZMax", target->targetPosZMax);
    }
    if (IS_VALID(target->targetPosZStep)) {
        cJSON_AddNumberToObject(root, "targetPosZStep", target->targetPosZStep);
    }

    // ========== ДВОИЧНЫЕ ТАРГЕТЫ ==========
    if (IS_VALID(target->targetIsOn)) {
        cJSON_AddBoolToObject(root, "targetIsOn", target->targetIsOn);
    }
    if (IS_VALID(target->targetIsOpen)) {
        cJSON_AddBoolToObject(root, "targetIsOpen", target->targetIsOpen);
    }
    if (IS_VALID(target->targetIsVentAuto)) {
        cJSON_AddBoolToObject(root, "targetIsVentAuto", target->targetIsVentAuto);
    }

    // ========== РЕЖИМ ==========
    if (IS_VALID(target->targetMode) && target->targetMode[0] != '\0') {
        cJSON_AddStringToObject(root, "targetMode", target->targetMode);
    }

    // Сериализация
    char *out = cJSON_PrintUnformatted(root);
    size_t n = 0;
    if (out) {
        size_t need = strlen(out);
        if (need + 1 <= cap) {
            memcpy(buf, out, need + 1);
            n = need;
        }
        cJSON_free(out);
    }
    cJSON_Delete(root);
    return n;
}