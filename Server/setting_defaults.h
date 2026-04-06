
#define MPB_PIN 13 // GPIO pin for Momentary Push Button
#define ADC_PIN 26 // ADC0 GPIO pin
#define LED_PIN 22 // GPIO pin for status LED

// Configuration for AP mode
#define WIFI_SSID_AP "PicoW_AP"
#define WIFI_PASSWORD_AP "password"

#define AP_IP_ADDR "192.168.4.1"
#define AP_NETMASK "255.255.255.0"
#define AP_GATEWAY "192.168.4.1"

// Configuration for STA mode
#define WIFI_SSID "Wireless-N"
#define WIFI_PASSWORD "wireless251"

// Default MQTT settings
#define MQTT_SERVER_HOST "192.168.0.12"
#define MQTT_SERVER_PORT 1883
#define MQTT_USER "mquser"
#define MQTT_PASSWORD "password"

#define DEF_PUB_INTERVAL 0
#define MQTT_STATE_TOPIC "tele/Water_Tank/STATE"
#if DEBUG_BUILD
#define MQTT_SENSOR_TOPIC "tele/Water_Tank/SENSOR_DBG"
#else
#define MQTT_SENSOR_TOPIC "tele/Water_Tank/SENSOR"
#endif
#define MQTT_CONFIG_TOPIC "cmnd/Water_Tank/CONFIG"

