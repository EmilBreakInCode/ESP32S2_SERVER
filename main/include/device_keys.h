// device_keys.h
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Полная структура STATE (фактические показания устройства)
 * Соответствует DeviceStateMqttDto из бэкенда
 */
typedef struct {
    // Обязательные поля
    bool isOn;

    // Фактические двоичные состояния
    bool isOpen;
    bool isOpen_valid;
    
    bool isVentAuto;
    bool isVentAuto_valid;

    // Датчики / вычисленные фактические значения
    double temp;
    bool temp_valid;
    
    double hum;
    bool hum_valid;
    
    double co2Ppm;
    bool co2Ppm_valid;
    
    double pressure;
    bool pressure_valid;
    
    double ambientLight;
    bool ambientLight_valid;

    double ventilation;
    bool ventilation_valid;
    
    double distance;
    bool distance_valid;

    // Скорость (факт)
    double speedKmH;
    bool speedKmH_valid;
    
    double speedMS;
    bool speedMS_valid;

    // Позиция (факт)
    double posX;
    bool posX_valid;
    
    double posY;
    bool posY_valid;
    
    double posZ;
    bool posZ_valid;

    // Питание/радио
    double batteryLevel;
    bool batteryLevel_valid;
    
    double voltage;
    bool voltage_valid;
    
    double signalStrength;
    bool signalStrength_valid;

    // Качество воздуха/шумы
    double pm2_5;
    bool pm2_5_valid;
    
    double pm10;
    bool pm10_valid;
    
    double tvoc;
    bool tvoc_valid;
    
    double noiseLevel;
    bool noiseLevel_valid;

    // Событийные флаги
    bool motionDetected;
    bool motionDetected_valid;
    
    bool smokeDetected;
    bool smokeDetected_valid;
    
    bool leakDetected;
    bool leakDetected_valid;

    // Наблюдаемый режим + диагностика
    char mode[32];
    bool mode_valid;
    
    int32_t errorCode;
    bool errorCode_valid;
    
    char statusMessage[128];
    bool statusMessage_valid;

    // Метаданные
    uint32_t seq;
    uint32_t heartbeatNonce;
    
    // Тип устройства
    char type[32];
    bool type_valid;
    
} device_state_t;

/**
 * Полная структура TARGET (желаемые значения и лимиты)
 * Соответствует DeviceTargetMqttDto из бэкенда
 */
typedef struct {
    // Температура
    double targetTemp;
    bool targetTemp_valid;
    double targetTempMin;
    bool targetTempMin_valid;
    double targetTempMax;
    bool targetTempMax_valid;
    double targetTempStep;
    bool targetTempStep_valid;

    // Влажность
    double targetHum;
    bool targetHum_valid;
    double targetHumMin;
    bool targetHumMin_valid;
    double targetHumMax;
    bool targetHumMax_valid;
    double targetHumStep;
    bool targetHumStep_valid;

    // CO2
    double targetCo2Ppm;
    bool targetCo2Ppm_valid;
    double targetCo2PpmMin;
    bool targetCo2PpmMin_valid;
    double targetCo2PpmMax;
    bool targetCo2PpmMax_valid;
    double targetCo2PpmStep;
    bool targetCo2PpmStep_valid;

    // Давление
    double targetPressure;
    bool targetPressure_valid;
    double targetPressureMin;
    bool targetPressureMin_valid;
    double targetPressureMax;
    bool targetPressureMax_valid;
    double targetPressureStep;
    bool targetPressureStep_valid;

    // Освещённость
    double targetAmbientLight;
    bool targetAmbientLight_valid;
    double targetAmbientLightMin;
    bool targetAmbientLightMin_valid;
    double targetAmbientLightMax;
    bool targetAmbientLightMax_valid;
    double targetAmbientLightStep;
    bool targetAmbientLightStep_valid;

    // Напряжение
    double targetVoltage;
    bool targetVoltage_valid;
    double targetVoltageMin;
    bool targetVoltageMin_valid;
    double targetVoltageMax;
    bool targetVoltageMax_valid;
    double targetVoltageStep;
    bool targetVoltageStep_valid;

    // Вентиляция
    double targetVentilation;
    bool targetVentilation_valid;
    double targetVentilationMin;
    bool targetVentilationMin_valid;
    double targetVentilationMax;
    bool targetVentilationMax_valid;
    double targetVentilationStep;
    bool targetVentilationStep_valid;

    // Дистанция
    double targetDistance;
    bool targetDistance_valid;
    double targetDistanceMin;
    bool targetDistanceMin_valid;
    double targetDistanceMax;
    bool targetDistanceMax_valid;
    double targetDistanceStep;
    bool targetDistanceStep_valid;

    // Скорость (км/ч)
    double targetSpeedKmH;
    bool targetSpeedKmH_valid;
    double targetSpeedKmHMin;
    bool targetSpeedKmHMin_valid;
    double targetSpeedKmHMax;
    bool targetSpeedKmHMax_valid;
    double targetSpeedKmHStep;
    bool targetSpeedKmHStep_valid;

    // Скорость (м/с)
    double targetSpeedMS;
    bool targetSpeedMS_valid;
    double targetSpeedMSMin;
    bool targetSpeedMSMin_valid;
    double targetSpeedMSMax;
    bool targetSpeedMSMax_valid;
    double targetSpeedMSStep;
    bool targetSpeedMSStep_valid;

    // Позиция X
    double targetPosX;
    bool targetPosX_valid;
    double targetPosXMin;
    bool targetPosXMin_valid;
    double targetPosXMax;
    bool targetPosXMax_valid;
    double targetPosXStep;
    bool targetPosXStep_valid;

    // Позиция Y
    double targetPosY;
    bool targetPosY_valid;
    double targetPosYMin;
    bool targetPosYMin_valid;
    double targetPosYMax;
    bool targetPosYMax_valid;
    double targetPosYStep;
    bool targetPosYStep_valid;

    // Позиция Z
    double targetPosZ;
    bool targetPosZ_valid;
    double targetPosZMin;
    bool targetPosZMin_valid;
    double targetPosZMax;
    bool targetPosZMax_valid;
    double targetPosZStep;
    bool targetPosZStep_valid;

    // Двоичные таргеты
    bool targetIsOn;
    bool targetIsOn_valid;
    
    bool targetIsOpen;
    bool targetIsOpen_valid;
    
    bool targetIsVentAuto;
    bool targetIsVentAuto_valid;

    // Желаемый режим
    char targetMode[32];
    bool targetMode_valid;
    
    // Поддерживаемые режимы (JSON массив строк)
    char supportedModes[256];  // JSON: ["auto", "manual", "schedule"]
    bool supportedModes_valid;
    
} device_target_t;

/**
 * Макросы для упрощения работы с опциональными полями
 */
#define SET_VALID_DOUBLE(field, value) \
    do { (field) = (value); (field##_valid) = true; } while(0)

#define SET_VALID_BOOL(field, value) \
    do { (field) = (value); (field##_valid) = true; } while(0)

#define SET_VALID_STRING(field, value) \
    do { strncpy((field), (value), sizeof(field)-1); (field)[sizeof(field)-1] = '\0'; (field##_valid) = true; } while(0)

#define SET_VALID_INT(field, value) \
    do { (field) = (value); (field##_valid) = true; } while(0)

#define CLEAR_VALID(field) \
    do { (field##_valid) = false; } while(0)

#define IS_VALID(field) ((field##_valid))

#ifdef __cplusplus
}
#endif