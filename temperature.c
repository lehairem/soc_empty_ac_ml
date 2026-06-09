/*
 * temperature.c
 *
 *  Created on: 28 mai 2026
 *      Author: allan
 */

#include "temperature.h"
#include "sl_sensor_rht.h"
#include "app_log.h"

static int16_t temperature_to_ble(int32_t temperature_milli_celsius)
{
  return (int16_t)(temperature_milli_celsius / 10);
}

sl_status_t get_temperature_ble(int16_t *temperature_ble)
{
  uint32_t humidity_sensor = 0;
  int32_t temperature_sensor = 0;
  sl_status_t sc;

  sc = sl_sensor_rht_get(&humidity_sensor, &temperature_sensor);

  if (sc != SL_STATUS_OK) {
    return sc;
  }

  *temperature_ble = temperature_to_ble(temperature_sensor);

  app_log_info("Temperature capteur = %ld milli-Celsius\n",
               (long)temperature_sensor);

  app_log_info("Temperature BLE = %d centiemes de degre\n",
               (int)(*temperature_ble));

  return SL_STATUS_OK;
}
