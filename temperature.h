/*
 * temperature.h
 *
 *  Created on: 28 mai 2026
 *      Author: allan
 */

#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include <stdint.h>
#include "sl_status.h"

sl_status_t get_temperature_ble(int16_t *temperature_ble);

#endif
