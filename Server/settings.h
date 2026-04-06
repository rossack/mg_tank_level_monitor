
#ifndef H_SETTINGS
#define H_SETTINGS

#define CARR16 16 // up to 15 characters
#define CARR32 32 // up to 31 characters

typedef struct SETTINGS_T_ {
    uint16_t checksum;
    char  wifi_ssid[CARR16];
    char wifi_pwd[CARR16];
    char mqtt_host[CARR32];
    uint16_t mqtt_port;
    char mqtt_user[CARR16];
    char mqtt_pwd[CARR16];
    char mqtt_state_topic[CARR32];
    char mqtt_sensor_topic[CARR32];
    char mqtt_config_topic[CARR32];
    uint16_t mqtt_pint;
    uint16_t data_lint;
} SETTINGS_T;


#ifdef __cplusplus
extern "C" {
#endif

//
// Functions to manage settings
// Values get saved to Flash memory
//
extern bool init_settings();
extern SETTINGS_T * get_settings();
extern bool save_settings();
extern void erase_settings();

#ifdef __cplusplus
}
#endif

#endif