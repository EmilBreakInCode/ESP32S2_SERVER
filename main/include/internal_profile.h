// internal_profile.h
#pragma once

// ВКЛЮЧИТЬ внутреннее устройство (климатический эмулятор)
#define INTDEV_ENABLE           1

// Идентификатор устройства
#define INTDEV_DEVICE_ID        "climat-emulator-01"
#define INTDEV_FW_VERSION       "climat-emu-v1.0.0"

// Периодики
#define INTDEV_STATE_PERIOD_MS  3000   // Публикация state каждые 3 сек
#define INTDEV_UPDATE_PERIOD_MS 1000   // Обновление эмуляции каждую секунду

// ========== НАЧАЛЬНЫЕ ЗНАЧЕНИЯ ==========
#define CLIMAT_INIT_TEMP        19.0   // °C
#define CLIMAT_INIT_HUM         35.0   // %
#define CLIMAT_INIT_CO2         850.0  // ppm

// ========== ЛИМИТЫ И ШАГИ ==========
// Температура
#define CLIMAT_TEMP_MIN         5.0
#define CLIMAT_TEMP_MAX         35.0
#define CLIMAT_TEMP_STEP        0.5
#define CLIMAT_TEMP_DEFAULT     22.0

// Влажность
#define CLIMAT_HUM_MIN          20.0
#define CLIMAT_HUM_MAX          80.0
#define CLIMAT_HUM_STEP         1.0
#define CLIMAT_HUM_DEFAULT      45.0

// CO2
#define CLIMAT_CO2_MIN          400.0
#define CLIMAT_CO2_MAX          2000.0
#define CLIMAT_CO2_STEP         10.0
#define CLIMAT_CO2_DEFAULT      600.0

// Вентиляция (0-100%)
#define CLIMAT_VENT_MIN         0.0
#define CLIMAT_VENT_MAX         100.0
#define CLIMAT_VENT_STEP        1.0
#define CLIMAT_VENT_DEFAULT     0.0

// ========== ПАРАМЕТРЫ ЭМУЛЯЦИИ ==========
#define CLIMAT_TEMP_CHANGE_RATE     0.1   // °C/сек
#define CLIMAT_HUM_CHANGE_RATE      0.5   // %/сек
#define CLIMAT_CO2_BASE_RISE        2.0   // ppm/сек (рост от дыхания)
#define CLIMAT_CO2_VENT_EFFICIENCY  0.5   // эффективность вентиляции
#define CLIMAT_CO2_AMBIENT          400.0 // ppm (уличный воздух)