// device_json_builder.h
#pragma once

#include "device_keys.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Собрать JSON для STATE
 * @return длина JSON строки, либо 0 при ошибке
 */
size_t build_device_state_json(const char *deviceId, const device_state_t *state, char *buf, size_t cap);

/**
 * Собрать JSON для TARGET snapshot
 * @return длина JSON строки, либо 0 при ошибке
 */
size_t build_device_target_json(const char *deviceId, const device_target_t *target, char *buf, size_t cap);

/**
 * Собрать JSON для CONSTITUTION (конфигурация устройства)
 * @return длина JSON строки, либо 0 при ошибке
 */
size_t build_device_capability_json(const char *deviceId, const device_target_t *target, char *buf, size_t cap);

/**
 * Собрать JSON для EXTERNAL устройства из структуры state
 * Используется для устройств, которые передают данные не в JSON формате
 * @return длина JSON строки, либо 0 при ошибке
 */
size_t build_external_device_state_json(const char *deviceId, const device_state_t *state, char *buf, size_t cap);

/**
 * Собрать JSON для EXTERNAL устройства из структуры target (constitution)
 * Используется для устройств, которые передают данные не в JSON формате
 * @return длина JSON строки, либо 0 при ошибке
 */
size_t build_external_device_capability_json(const char *deviceId, const device_target_t *target, char *buf, size_t cap);

#ifdef __cplusplus
}
#endif