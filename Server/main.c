//
// Code derived from Mongoose Copyright (c) 2020-2023 Cesanta Software Limited
// All rights reserved

#include "mongoose.h"
#include "net.h"
#include "pico/cyw43_arch.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"
#include "hardware/watchdog.h"
#include "setting_defaults.h"
#include "settings.h"
#include "datalogger.h"
#include "button.h"

/* TODO list
- Add MQTT disconnect/reconnect handling (currently just relies on the keep-alive ping to detect and reconnect)
- Add some error handling and logging around MQTT connection and publish failures
- Add some range checking and validation around the settings values (e.g. MQTT port, publish interval, etc)
- Clean up includes and refactor to reduce coupling between modules (e.g. settings, datalogger, button, etc)
- Web UI If Pub interval > 0 then enable MQTT check box
- MQTT subscribe to config topic and allow settings to be updated via MQTT as well as Web UI
- MQTT publish error messages to a topic for visibility in the MQTT broker (currently only logs to console)
- Smooting of ADC values (e.g. moving average filter) to reduce noise in the readings
- Should data logging be enabled in AP mode or only in STA mode? Currently it's only enabled in STA mode, but maybe it should be independent of the WiFi mode?
- Add a factory reset function long button press to clear settings

*/

// Global variables TBD - need to be refactored into a context struct passed around
static bool volatile reboot_pending = false;
static bool volatile factory_reset_pending = false;
bool wifi_ap_mode = false;
static button_t button;
char device_name[CARR16];

void set_device_name() {
    char pico_idstr[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1];
    pico_get_unique_board_id_string(pico_idstr, sizeof(pico_idstr));
    snprintf(device_name, sizeof(device_name),"PicoW-%s", &pico_idstr[8]); // just use 2nd half of ID string
}

void extInterrupt(uint gpio, uint32_t hw_e) {
    if (gpio == MPB_PIN) {
        button_interrupt_handler(gpio, hw_e); // notify the button object
    } else {
        MG_DEBUG(("Interrupt on unknown GPIO:%d\n", gpio));
    }
}

//
// buttonEvent() can be polled OR called from ISR context, in which case it must
// execute quickly and not call any blocking functions (e.g. MQTT publish or Flash erase).
//
void buttonEvent(button_event_t e) {
    switch (e) {
      case CLICK:
        break;
      case DBCLICK:
        reboot_pending = true;
        break;
      case LPRESS:
        factory_reset_pending = true;
        reboot_pending = true;
        break;
    }
}

void toggleLED(void *arg) {
  bool led_state = gpio_get(LED_PIN);
  if (arg != NULL) {
    struct mg_mgr *mgr = (struct mg_mgr *) arg;
    if (mgr->ifp != NULL && mgr->ifp->state != MG_TCPIP_STATE_READY) {
      led_state = false; // Solid ON while connecting to WiFi
    }
  }
  led_state = !led_state; // toggle state
  cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, led_state); // NB: LED toggle must not be called before cyw43 init()
  gpio_put(LED_PIN, led_state);
}

//
// This function is called from the Web API (reboot/reset/settings change)
// or from the button interrupt routine dealing with a long button press (reset).
//
void do_system_restart(void * arg) {
  reboot_pending = true;
}

void log_data(void * arg) {
  adc_select_input(0);
  int value = adc_read();
  data_logger_write_sample(value, mg_now()); // epoch time
}


void wifi_setconfig(void *data) {
  SETTINGS_T * settings = get_settings();
  struct mg_tcpip_driver_pico_w_data *d = (struct mg_tcpip_driver_pico_w_data *) data;
  struct mg_wifi_data *wifi = &d->wifi;
  wifi->ssid = settings->wifi_ssid;
  wifi->pass = settings->wifi_pwd;
  wifi->apssid = WIFI_SSID_AP;
  wifi->appass = WIFI_PASSWORD_AP;
  wifi->apip = MG_IPV4(192, 168, 4, 1);
  wifi->apmask = MG_IPV4(255, 255, 255, 0);
  wifi->security = 0;
  wifi->apsecurity = 0;
  wifi->apchannel = 10;
  wifi->apmode = wifi_ap_mode;
}

int main(void) {
  stdio_init_all();
  struct mg_mgr mgr;

// Initialise ADC and GPIO pins
  adc_init();
  adc_set_temp_sensor_enabled(true);
  adc_gpio_init(ADC_PIN); // Set GPIO26 (channel 0) high-impedance for analog input
  gpio_init(LED_PIN);
  gpio_set_dir(LED_PIN, GPIO_OUT);

  button_init(&button);
  button_gpio_setup(&button, MPB_PIN);
  gpio_set_irq_enabled_with_callback(MPB_PIN, GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE, true, &extInterrupt);

  set_device_name();
  wifi_ap_mode = !init_settings(); // If no settings start in AP mode (wifi config present)

  mg_log_set(MG_LL_DEBUG);
  mg_mgr_init(&mgr); // also calls wifi_setconfig() to populate WiFi config from settings
  MG_INFO(("Starting up in %s mode\n", wifi_ap_mode ? "AP" : "STA"));

  if (wifi_ap_mode) {
    // In AP mode, just toggle the LED to show we're alive and waiting for config
    mg_timer_add(&mgr, 250, MG_TIMER_REPEAT, toggleLED, NULL);
  } else {
    mg_timer_add(&mgr, 1000, MG_TIMER_REPEAT, toggleLED, &mgr);
    uint32_t data_interval = get_settings()->data_lint; // TBD range check
    data_logger_init(data_interval);
    mg_timer_add(&mgr, data_interval * 1000, MG_TIMER_REPEAT, log_data, NULL);
  }

  //struct mg_tcpip_driver_pico_w_data * wifi_data = (struct mg_tcpip_driver_pico_w_data *)mgr.ifp->driver_data;
  //bool apmode = wifi_data->wifi.apmode;

  net_init(&mgr);

  while (!reboot_pending) {
    mg_mgr_poll(&mgr, 10);
    buttonEvent(button_get_event(&button)); // poll for a button event
  }
  if (factory_reset_pending) erase_settings();
  mg_mgr_free(&mgr);
  cyw43_arch_deinit();
  watchdog_reboot(0, 0, 0);
  return 0;
}
