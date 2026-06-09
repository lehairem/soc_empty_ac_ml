/***************************************************************************//**
 * @file
 * @brief Core application logic.
 *******************************************************************************
 * # License
 * <b>Copyright 2020 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: Zlib
 *
 * The licensor of this software is Silicon Laboratories Inc.
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 *
 ******************************************************************************/
#include "em_common.h"
#include "app_assert.h"
#include "sl_bluetooth.h"
#include "app.h"
#include "app_log.h"
#include "sl_sensor_rht.h"
#include "temperature.h"
#include "gatt_db.h"
#include "sl_sleeptimer.h"
#include <stdbool.h>
#include "sl_simple_led_instances.h"
#include "lumiere.h"
#include "sl_sensor_light.h"

#define TEMPERATURE_TIMER_SIGNAL (1<<0)

// The advertising set handle allocated from Bluetooth stack.
static uint8_t advertising_set_handle = 0xff;
static int16_t temp = 0;
static uint16_t irradiance = 0;


static sl_sleeptimer_timer_handle_t temperature_timer;
static bool temperature_timer_running = false;
static uint8_t temperature_connection = 0xff;

static bool temperature_notify_enabled = false;
static bool irradiance_notify_enabled = false;

static void temperature_timer_callback(sl_sleeptimer_timer_handle_t *handle,
                                       void *callback_data)
{
  (void)handle;
  (void)callback_data;

  sl_bt_external_signal(TEMPERATURE_TIMER_SIGNAL);
}


/**************************************************************************//**
 * Application Init.
 *****************************************************************************/
SL_WEAK void app_init(void)
{
  /////////////////////////////////////////////////////////////////////////////
  // Put your additional application init code here!                         //
  // This is called once during start-up.                                    //
  /////////////////////////////////////////////////////////////////////////////
  app_log_info("%s\n", __FUNCTION__);

}

/**************************************************************************//**
 * Application Process Action.
 *****************************************************************************/
SL_WEAK void app_process_action(void)
{
  /////////////////////////////////////////////////////////////////////////////
  // Put your additional application code here!                              //
  // This is called infinitely.                                              //
  // Do not call blocking functions from here!                               //
  /////////////////////////////////////////////////////////////////////////////
}

/**************************************************************************//**
 * Bluetooth stack event handler.
 * This overrides the dummy weak implementation.
 *
 * @param[in] evt Event coming from the Bluetooth stack.
 *****************************************************************************/
void sl_bt_on_event(sl_bt_msg_t *evt)
{
  sl_status_t sc;

  switch (SL_BT_MSG_ID(evt->header)) {
    // -------------------------------
    // This event indicates the device has started and the radio is ready.
    // Do not call any stack command before receiving this boot event!
    case sl_bt_evt_system_boot_id:
      // Create an advertising set.
      sc = sl_bt_advertiser_create_set(&advertising_set_handle);
      app_assert_status(sc);

      // Generate data for advertising
      sc = sl_bt_legacy_advertiser_generate_data(advertising_set_handle,
                                                 sl_bt_advertiser_general_discoverable);
      app_assert_status(sc);

      // Set advertising interval to 100ms.
      sc = sl_bt_advertiser_set_timing(
        advertising_set_handle,
        160, // min. adv. interval (milliseconds * 1.6)
        160, // max. adv. interval (milliseconds * 1.6)
        0,   // adv. duration
        0);  // max. num. adv. events
      app_assert_status(sc);
      // Start advertising and enable connections

      sc = sl_bt_legacy_advertiser_start(advertising_set_handle,
                                         sl_bt_legacy_advertiser_connectable);
      app_assert_status(sc);
      break;

      ///////////////////////////////////////////////////////////////////////////

    // -------------------------------
    // This event indicates that a new connection was opened.



    case sl_bt_evt_connection_opened_id:
      app_log_info("%s Connexion à la carte ok\n", __FUNCTION__ );

        sc = sl_sensor_rht_init();
        app_assert_status(sc);

        app_log_info("%s Capteur carte initialisé\n", __FUNCTION__ );

        sc = sl_sensor_light_init();
        app_assert_status(sc);

        app_log_info("%s Capteur lumiere initialisé\n", __FUNCTION__);

        sl_simple_led_init_instances();
        app_log_info("LED initialisee\n\n");
      break;


      ///////////////////////////////////////////////////////////////////////////

    // -------------------------------
    // This event indicates that a connection was closed.


    case sl_bt_evt_connection_closed_id:
      app_log_info("%s Déconnexion de la carte \n", __FUNCTION__ );

      if (temperature_timer_running == true) {
        sc = sl_sleeptimer_stop_timer(&temperature_timer);
        app_assert_status(sc);

        temperature_timer_running = false;
      }

      temperature_connection = 0xff;

      temperature_notify_enabled = false;
      irradiance_notify_enabled = false;

        sl_sensor_rht_deinit();


        app_log_info("%s Capteur carte déinitialisé\n", __FUNCTION__ );

        sl_sensor_light_deinit();

        app_log_info("%s Capteur lumiere déinitialisé\n", __FUNCTION__);


      // Generate data for advertising
      sc = sl_bt_legacy_advertiser_generate_data(advertising_set_handle,
                                                 sl_bt_advertiser_general_discoverable);
      app_assert_status(sc);

      // Restart advertising after client has disconnected.
      sc = sl_bt_legacy_advertiser_start(advertising_set_handle,
                                         sl_bt_legacy_advertiser_connectable);
      app_assert_status(sc);
      break;


      ///////////////////////////////////////////////////////////////////////////

    case sl_bt_evt_gatt_server_user_read_request_id:

      uint16_t sent_len = 0;

        app_log_info("%s Evenement de lecture\n", __FUNCTION__);

        if (evt->data.evt_gatt_server_user_read_request.characteristic == gattdb_temperature_0) {
          app_log_info("Lecture de la caracteristique Temperature\n");

          sc = get_temperature_ble(&temp);
          app_assert_status(sc);

          sc = sl_bt_gatt_server_send_user_read_response(
              evt->data.evt_gatt_server_user_read_request.connection,
              gattdb_temperature_0,
              0,
              sizeof(temp),
              (uint8_t *)&temp,
              &sent_len);

          app_assert_status(sc);

          app_log_info("Temperature envoyée = %d\n", (int)temp);
          app_log_info("Nombre d'octets envoyés = %d\n", (int)sent_len); }



          if (evt->data.evt_gatt_server_user_read_request.characteristic == gattdb_irradiance_0) {
            app_log_info("Lecture de la caractéristique Irradiance\n");

            sc = get_irradiance_ble(&irradiance);
            app_assert_status(sc);

            sc = sl_bt_gatt_server_send_user_read_response(
                evt->data.evt_gatt_server_user_read_request.connection,
                gattdb_irradiance_0,
                0,
                sizeof(irradiance),
                (uint8_t *)&irradiance,
                &sent_len);

            app_assert_status(sc);

            app_log_info("Irradiance envoyée = %u\n", (unsigned int)irradiance);
            app_log_info("Nombre d'octets envoyés = %d\n", (int)sent_len);
          }


      break;






    ///////////////////////////////////////////////////////////////////////////
    // Add additional event handlers here as your application requires!      //
    ///////////////////////////////////////////////////////////////////////////

    case sl_bt_evt_gatt_server_characteristic_status_id:
    {
      if ((evt->data.evt_gatt_server_characteristic_status.status_flags
           & sl_bt_gatt_server_client_config) != 0) {

        if (evt->data.evt_gatt_server_characteristic_status.characteristic == gattdb_temperature_0) {
          app_log_info("Changement Notify sur Température\n");

          if (evt->data.evt_gatt_server_characteristic_status.client_config_flags
              == sl_bt_gatt_notification) {

            app_log_info("Notify Température ACTIVE\n");

            temperature_notify_enabled = true;
            temperature_connection = evt->data.evt_gatt_server_characteristic_status.connection;

            if (temperature_timer_running == false) {
              sc = sl_sleeptimer_start_periodic_timer_ms(&temperature_timer,
                                                         1000,
                                                         temperature_timer_callback,
                                                         NULL,
                                                         0,
                                                         0);
              app_assert_status(sc);

              temperature_timer_running = true;
              app_log_info("Timer démarré\n");
            }

          } else if (evt->data.evt_gatt_server_characteristic_status.client_config_flags
                     == sl_bt_gatt_disable) {

            app_log_info("Notify Température DESACTIVE\n");

            temperature_notify_enabled = false;
          }
        }

        if (evt->data.evt_gatt_server_characteristic_status.characteristic == gattdb_irradiance_0) {
          app_log_info("Changement Notify sur Irradiance\n");

          if (evt->data.evt_gatt_server_characteristic_status.client_config_flags
              == sl_bt_gatt_notification) {

            app_log_info("Notify Irradiance ACTIVE\n");

            irradiance_notify_enabled = true;
            temperature_connection = evt->data.evt_gatt_server_characteristic_status.connection;

            if (temperature_timer_running == false) {
              sc = sl_sleeptimer_start_periodic_timer_ms(&temperature_timer,
                                                         1000,
                                                         temperature_timer_callback,
                                                         NULL,
                                                         0,
                                                         0);
              app_assert_status(sc);

              temperature_timer_running = true;
              app_log_info("Timer demarre\n");
            }

          } else if (evt->data.evt_gatt_server_characteristic_status.client_config_flags
                     == sl_bt_gatt_disable) {

            app_log_info("Notify Irradiance DESACTIVE\n");

            irradiance_notify_enabled = false;
          }
        }

        if ((temperature_notify_enabled == false)
            && (irradiance_notify_enabled == false)
            && (temperature_timer_running == true)) {

          sc = sl_sleeptimer_stop_timer(&temperature_timer);
          app_assert_status(sc);

          temperature_timer_running = false;
          temperature_connection = 0xff;

          app_log_info("Timer arretééééééé\n");
        }
      }

      break;
    }

    ///////////////////////////////////////////////////////////////////////////


    case sl_bt_evt_system_external_signal_id:
    {
      if ((evt->data.evt_system_external_signal.extsignals
           & TEMPERATURE_TIMER_SIGNAL) != 0) {

        app_log_info("Signal timer recu\n");

        if (temperature_connection != 0xff) {

          if (temperature_notify_enabled == true) {
            sc = get_temperature_ble(&temp);
            app_assert_status(sc);

            sc = sl_bt_gatt_server_send_notification(
                temperature_connection,
                gattdb_temperature_0,
                sizeof(temp),
                (const uint8_t *)&temp);

            app_assert_status(sc);

            app_log_info("Notification Temperature envoyée = %d\n", (int)temp);
          }

          if (irradiance_notify_enabled == true) {
            sc = get_irradiance_ble(&irradiance);
            app_assert_status(sc);

            sc = sl_bt_gatt_server_send_notification(
                temperature_connection,
                gattdb_irradiance_0,
                sizeof(irradiance),
                (const uint8_t *)&irradiance);

            app_assert_status(sc);

            app_log_info("Notification Irradiance envoyée = %u\n",
                         (unsigned int)irradiance);
          }
        }
      }

      break;
    }

    ///////////////////////////////////////////////////////////////////////////

    case sl_bt_evt_gatt_server_user_write_request_id:
    {
      app_log_info("Evènement WRITE recu\n");

      app_log_info("att_opcode = 0x%02x\n",
                   evt->data.evt_gatt_server_user_write_request.att_opcode);

      if (evt->data.evt_gatt_server_user_write_request.att_opcode
          == sl_bt_gatt_write_request) {
        app_log_info("C'est un WRITE REQUEST\n");
      } else if (evt->data.evt_gatt_server_user_write_request.att_opcode
                 == sl_bt_gatt_write_command) {
        app_log_info("C'est un WRITE COMMAND\n");
      }

      if (evt->data.evt_gatt_server_user_write_request.characteristic == gattdb_digital_0) {
        app_log_info("Write sur la caractéristique Digital\n");

        if (evt->data.evt_gatt_server_user_write_request.value.len > 0) {
          uint8_t digital_value;

          digital_value = evt->data.evt_gatt_server_user_write_request.value.data[0];

          app_log_info("Valeur ecrite = %d\n", (int)digital_value);

          if (digital_value == 0) {
            sl_led_turn_off(SL_SIMPLE_LED_INSTANCE(0));
            app_log_info("Digital INACTIVE : LED éteinte\n");
          } else {
            sl_led_turn_on(SL_SIMPLE_LED_INSTANCE(0));
            app_log_info("Digital ACTIVE : LED allumée\n");
          }
        }

        if (evt->data.evt_gatt_server_user_write_request.att_opcode
            == sl_bt_gatt_write_request) {

          sc = sl_bt_gatt_server_send_user_write_response(
              evt->data.evt_gatt_server_user_write_request.connection,
              gattdb_digital_0,
              0);

          app_assert_status(sc);

          app_log_info("Write response envoyée\n");
        }
      }

      break;
    }
    ///////////////////////////////////////////////////////////////////////////

    // -------------------------------
    // Default event handler.
    default:
      break;
  }
}
