/*
 * lumiere.c
 *
 *  Created on: 9 juin 2026
 *      Author: allan
 */

#include "lumiere.h"
#include "sl_sensor_light.h"
#include "app_log.h"

static uint16_t lux_to_irradiance_ble(float lux)
{
  uint16_t irradiance_ble = 0;

  irradiance_ble = (uint16_t)(lux * 10.0f / 683.0f);

  return irradiance_ble;
}

sl_status_t get_irradiance_ble(uint16_t *irradiance_ble)
{
  float lux = 0.0f;
  float uvi = 0.0f;
  sl_status_t sc;

  sc = sl_sensor_light_get(&lux, &uvi);

  if (sc != SL_STATUS_OK) {
    return sc;
  }

  *irradiance_ble = lux_to_irradiance_ble(lux);

  app_log_info("Lux = %ld\n", (long)lux);
  app_log_info("UVI = %ld\n", (long)uvi);
  app_log_info("Irradiance BLE = %u\n", (unsigned int)(*irradiance_ble));

  return SL_STATUS_OK;
}
