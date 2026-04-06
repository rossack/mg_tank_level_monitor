//
// Code derived from Mongoose Copyright (c) 2023 Cesanta Software Limited
// All rights reserved

#include "net.h"
#include "flash_memory.h"
#include <malloc.h>
#include <setting_defaults.h>
#include "settings.h"
#include "datalogger.h"
#include "utils.h"

extern void do_system_restart(void * arg);
extern char device_name[];
extern bool wifi_ap_mode;

static struct mg_connection *g_mqtt_conn;  // MQTT client connection
static const char *s_json_header =
    "Content-Type: application/json\r\n"
    "Cache-Control: no-cache\r\n";

//
// Get the scan result, convert it to a JSON string and append the string to scanResults
// Calculate roomLeft by sizing the current result to see if it will fit
//
int scan_result_cb(void * p, const cyw43_ev_scan_result_t * scan_result) {
    struct mg_iobuf * iobuf = (struct mg_iobuf * )p;
    int room_left = iobuf->size - iobuf->len - 3; // allow for the closing "]}\NULL chars"
    char res_str[128]; // SSID max=32 chars + RSSI + Channel
    int res_len = snprintf(res_str, sizeof(res_str),
        "{\"SSID\":\"%s\",\"RSSI\":%d,\"chan\":%u},",
        scan_result->ssid, scan_result->rssi, scan_result->channel);

    MG_DEBUG(("SSID: %s | Signal Strength: %d dBm | Channel: %d\n",
            scan_result->ssid, scan_result->rssi, scan_result->channel));

    // Ignore SSID duplicates
    char dup[32];
    snprintf(dup, sizeof(dup), "\"%s\"", (char *)scan_result->ssid);
    if (strstr(iobuf->buf, dup) == NULL) {
      // Check if enough room and append the result to the buffer
      if ((room_left > res_len)) {
        strncpy(&iobuf->buf[iobuf->len], res_str, res_len);
        iobuf->len += res_len;
      } else {
        if (mg_iobuf_resize(iobuf, iobuf->size * 2)) {
          MG_DEBUG(("Resized scan buffer to %u bytes\n", iobuf->size));
          strncpy(&iobuf->buf[iobuf->len], res_str, res_len);
          iobuf->len += res_len;
        } else {
          MG_ERROR(("Not enough room to add SSID: %s\n", scan_result->ssid));
        }
      }
    }
    return 0;
}

static void handle_wifi_scan_get(struct mg_connection *c) {
  if (wifi_ap_mode) {
    struct mg_iobuf scans;
    if (!mg_iobuf_init(&scans,256,0)) {
      MG_ERROR(("Failed to initialize scan buffer\n"));
      mg_http_reply(c, 500, "", "Internal Server Error: OOM\n");
      return;
    }

    strcpy(scans.buf, "{\"scans\":["); // {"scans":[ .. ]}
    scans.len = 10;

    // Start the Wi-Fi scan
    cyw43_wifi_scan_options_t scan_options = {0};
    cyw43_wifi_scan(&cyw43_state, &scan_options, &scans, &scan_result_cb);

    // Wait for the scan to complete
    while (cyw43_wifi_scan_active(&cyw43_state)) {
        cyw43_arch_poll();
        sleep_ms(100);
    }
    if (scans.buf[scans.len-1] == ',') scans.len -= 1; // remove the last comma
    scans.buf[scans.len] = ']'; // close the array
    scans.buf[++scans.len] = '}'; // close the JSON object
    scans.buf[++scans.len] = 0; //
    mg_http_reply(c, 200, s_json_header,"%.*s\n", scans.len, scans.buf);
    mg_iobuf_free(&scans);
  } else {
      mg_http_reply(c, 200, s_json_header, "{%m:[], %m:%m }\n",
                MG_ESC("scans"), MG_ESC("error"),
                MG_ESC("WiFi scanning is only available in setup mode"));
  }
}



static void handle_debug(struct mg_connection *c, struct mg_http_message *hm) {
  int level = (int) mg_json_get_long(hm->body, "$.level", MG_LL_DEBUG);
  mg_log_set(level);
  mg_http_reply(c, 200, "", "Debug level set to %d\n", level);
}

static void handle_level_get(struct mg_connection *c) {
  mg_http_reply(c, 200, s_json_header, "{%m:%u, %m:%.3f, %m:%llu}\n",
                MG_ESC("ADC"), get_adc_raw(),
                MG_ESC("voltage"), get_adc_voltage(),
                MG_ESC("timestamp"), mg_now());
}


static size_t json_copy_status(char * dest, size_t dlen, struct mg_connection *c) {
  int32_t rssi;
  cyw43_wifi_get_rssi(&cyw43_state, &rssi);
  uint8_t mac[6];
  cyw43_wifi_get_mac(&cyw43_state, CYW43_ITF_AP, mac);
  char ip_str[32];
  uint32_t ip_addr = c->mgr->ifp->ip;
  snprintf(ip_str, sizeof(ip_str), "\"%d.%d.%d.%d\"", ip_addr & 0xFF, (ip_addr >> 8) & 0xFF, (ip_addr >> 16) & 0xFF, (ip_addr >> 24) & 0xFF);
  struct mallinfo meminfo;
  meminfo = mallinfo();
  SETTINGS_T * settings = get_settings();
  size_t num;
  num = mg_snprintf(dest, dlen,
                "{%m:%m,%m:%.1f,%m:%llu,%m:%d,%m:%m,%m:%s,%m:%m,%m:%m,%m:%d}",
                MG_ESC("Version"), MG_ESC(PROGRAM_VERSION), // From CMakeLists.txt
                MG_ESC("Temp"), read_onboard_temperature(),
                MG_ESC("UptimeSec"), mg_millis() / 1000,
                MG_ESC("RSSI"), rssi,
                MG_ESC("SSID"), MG_ESC(settings->wifi_ssid),
                MG_ESC("IP"), ip_str,
                MG_ESC("mac"), mg_print_mac, mac,
                MG_ESC("MQTT_CID"), MG_ESC(device_name),
                MG_ESC("MemFree"), meminfo.fordblks);
  return num;
}

static void handle_status_get(struct mg_connection *c) {
  char buf[255];
  json_copy_status(buf, sizeof(buf), c);
  mg_http_reply(c, 200, s_json_header,"%s\n", buf);
}


static size_t print_logdata(void (*out)(char, void *), void *ptr, va_list *ap) {
  data_logger_t *logger = va_arg(*ap, data_logger_t *);

  size_t written = 0;
  size_t start = (logger->head + logger->buffer_size - logger->count) % logger->buffer_size;
  for (size_t i = 0; i < logger->count; i++) {
        uint32_t val = logger->buffer[(start + i) % logger->buffer_size];
        written += mg_xprintf(out, ptr, "%u%s", val,(i < logger->count - 1) ? "," : "");
  }
  return written;
}

static void handle_datalog_get(struct mg_connection *c,
                              struct mg_http_message *hm) {
// {"DataInt":10,"TimeToNext":223,"Values":[250, 255, 260]}
  data_logger_t *logger = data_logger_get();
  mg_http_reply(c, 200, s_json_header, "{%m:%u, %m:%llu, %m:[%M]}\n",
          MG_ESC("DataIntSec"), logger->data_interval,
          MG_ESC("timestamp"), logger->timestamp,
          MG_ESC("values"), print_logdata, logger);

}

static bool json_copy_str(char * dest, size_t dlen, struct mg_str body, char *path) {
  char *s = mg_json_get_str(body, path);
  if (s == NULL) return false;
  mg_snprintf(dest, dlen, "%s", s);
  mg_free(s);
  return true;
}

static void handle_settings_set(struct mg_connection *c, struct mg_str body) {
  bool ok = true;
  SETTINGS_T * settings = get_settings();

  ok = json_copy_str(settings->wifi_ssid,sizeof(settings->wifi_ssid),body, "$.wifiSsid");
  ok = ok && json_copy_str(settings->wifi_pwd,sizeof(settings->wifi_pwd),body, "$.wifiPassword");
  ok = ok && json_copy_str(settings->mqtt_host,sizeof(settings->mqtt_host),body, "$.mqttBroker");
  settings->mqtt_port = (uint16_t) mg_json_get_long(body, "$.mqttPort", 0);
  ok = ok && json_copy_str(settings->mqtt_user,sizeof(settings->mqtt_user),body, "$.mqttUser");
  ok = ok && json_copy_str(settings->mqtt_pwd,sizeof(settings->mqtt_pwd),body, "$.mqttPassword");
  ok = ok && json_copy_str(settings->mqtt_state_topic,sizeof(settings->mqtt_state_topic),body, "$.stateTopic");
  ok = ok && json_copy_str(settings->mqtt_sensor_topic,sizeof(settings->mqtt_sensor_topic),body, "$.sensorTopic");
  ok = ok && json_copy_str(settings->mqtt_config_topic,sizeof(settings->mqtt_config_topic),body, "$.configTopic");
  settings->mqtt_pint = (uint16_t) mg_json_get_long(body, "$.publishIntervalSeconds", 0);
  settings->data_lint = (uint16_t) mg_json_get_long(body, "$.logIntervalSeconds", 0);

  bool mqttEnabled;
   mg_json_get_bool(body  , "$.mqttEnabled", &mqttEnabled);
   if (!mqttEnabled) {
    settings->mqtt_pint = 0;
   }

  // Save to Flash memory
  ok = ok && save_settings();
  if (ok) {
    // Reboot to apply new settings
    mg_timer_add(c->mgr, 1000, MG_TIMER_ONCE,
                 do_system_restart, NULL);
  }

  mg_http_reply(c, 200, s_json_header,
                "{%m:%s,%m:%m}",                          //
                MG_ESC("status"), ok ? "true" : "false",  //
                MG_ESC("message"), MG_ESC(ok ? "Success" : "Failed"));
}

static void handle_settings_get(struct mg_connection *c) {
  SETTINGS_T * settings = get_settings();
  mg_http_reply(c, 200, s_json_header, "{%m:%m,%m:%m,%m:%m,%m:%hu,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m,%m:%hu,%m:%hu}\n",  //
                MG_ESC("wifiSsid"), MG_ESC(settings->wifi_ssid),    //
                MG_ESC("wifiPassword"), MG_ESC(settings->wifi_pwd),
                MG_ESC("mqttBroker"), MG_ESC(settings->mqtt_host),
                MG_ESC("mqttPort"), settings->mqtt_port,
                MG_ESC("mqttUser"), MG_ESC(settings->mqtt_user),
                MG_ESC("mqttPassword"), MG_ESC(settings->mqtt_pwd),
                MG_ESC("stateTopic"), MG_ESC(settings->mqtt_state_topic),
                MG_ESC("sensorTopic"), MG_ESC(settings->mqtt_sensor_topic),
                MG_ESC("configTopic"), MG_ESC(settings->mqtt_config_topic),
                MG_ESC("publishIntervalSeconds"), settings->mqtt_pint,
                MG_ESC("logIntervalSeconds"), settings->data_lint
                );
}


static void handle_firmware_upload(struct mg_connection *c,
                                   struct mg_http_message *hm) {
  char name[64], offset[20], total[20];
  struct mg_str data = hm->body;
  long ofs = -1, tot = -1;
  name[0] = offset[0] = '\0';
  mg_http_get_var(&hm->query, "name", name, sizeof(name));
  mg_http_get_var(&hm->query, "offset", offset, sizeof(offset));
  mg_http_get_var(&hm->query, "total", total, sizeof(total));
  MG_INFO(("File %s, offset %s, len %lu", name, offset, data.len));

  if ((ofs = mg_json_get_long(mg_str(offset), "$", -1)) < 0 ||
      (tot = mg_json_get_long(mg_str(total), "$", -1)) < 0) {
    mg_http_reply(c, 500, "", "offset and total not set\n");
  } else if (ofs == 0 && mg_ota_begin((size_t) tot) == false) {
    mg_http_reply(c, 500, "", "mg_ota_begin(%ld) failed\n", tot);
  } else if (data.len > 0 && mg_ota_write(data.buf, data.len) == false) {
    mg_http_reply(c, 500, "", "mg_ota_write(%lu) @%ld failed\n", data.len, ofs);
    mg_ota_end(); // reset the flash size
  } else if (data.len == 0) { // RGA: End of upload, verify and reboot
    if (mg_ota_end() == false) {
      mg_http_reply(c, 500, "", "mg_ota_end() failed\n", tot);
    } else {
      mg_http_reply(c, 200, "", "Upload complete, rebooting...\n");
      c->is_draining = 1;
      mg_timer_add(c->mgr, 1000, MG_TIMER_ONCE,
               mg_ota_commit, NULL);
    }
  } else {
    mg_http_reply(c, 200, s_json_header, "true\n");
  }
}



static void handle_system_reboot(struct mg_connection *c,
                                 struct mg_http_message *hm) {
  mg_http_reply(c, 200, "", "Server Rebooting...\n");
  c->is_draining = 1;
  mg_timer_add(c->mgr, 1000, MG_TIMER_ONCE,
               do_system_restart, NULL);
}

static void handle_system_factory_reset(struct mg_connection *c,
                                        struct mg_http_message *hm) {
  mg_http_reply(c, 200, "", "Factory reset. Rebooting to WiFi AP Mode...\n");
  c->is_draining = 1;
  erase_settings();
  mg_timer_add(c->mgr, 1000, MG_TIMER_ONCE,
               do_system_restart, NULL);
}


// HTTP request handler function
static void http_handler(struct mg_connection *c, int ev, void *ev_data) {

  if (ev == MG_EV_ACCEPT) {
    if (c->is_tls) {  // TLS listener!
      struct mg_tls_opts opts = {0};
      opts.cert = mg_unpacked("/certs/server_cert.pem");
      opts.key = mg_unpacked("/certs/server_key.pem");
      mg_tls_init(c, &opts);
    }
  } else if (ev == MG_EV_HTTP_MSG) {
    struct mg_http_message *hm = (struct mg_http_message *) ev_data;

    if (mg_match(hm->uri, mg_str("/api/debug"), NULL)) {
      handle_debug(c, hm);
    } else if (mg_match(hm->uri, mg_str("/api/wifi_scan/get"), NULL)) {
      handle_wifi_scan_get(c);
    } else if (mg_match(hm->uri, mg_str("/api/level/get"), NULL)) {
      handle_level_get(c);
    } else if (mg_match(hm->uri, mg_str("/api/status/get"), NULL)) {
      handle_status_get(c);
    } else if (mg_match(hm->uri, mg_str("/api/datalog/get"), NULL)) {
      handle_datalog_get(c, hm);
    } else if (mg_match(hm->uri, mg_str("/api/settings/get"), NULL)) {
      handle_settings_get(c);
    } else if (mg_match(hm->uri, mg_str("/api/settings/set"), NULL)) {
      handle_settings_set(c, hm->body);
    } else if (mg_match(hm->uri, mg_str("/api/firmware/upload"), NULL)) {
      handle_firmware_upload(c, hm);
    } else if (mg_match(hm->uri, mg_str("/api/system/reboot"), NULL)) {
      handle_system_reboot(c, hm);
    } else if (mg_match(hm->uri, mg_str("/api/system/factory-reset"), NULL)) {
      handle_system_factory_reset(c, hm);
    } else if (mg_match(hm->uri, mg_str("/system"), NULL) ||
              ((mg_match(hm->uri, mg_str("/settings"), NULL)))){
      mg_http_reply(c, 302, "Location: /\r\n", "");
    }
    else {
      struct mg_http_serve_opts opts;
      memset(&opts, 0, sizeof(opts));
#if MG_ARCH == MG_ARCH_UNIX || MG_ARCH == MG_ARCH_WIN32
      opts.root_dir = "web_root";  // On workstations, use filesystem
#else
      opts.root_dir = "/web_root";  // On embedded, use packed files
      opts.fs = &mg_fs_packed;
#endif
      mg_http_serve_dir(c, ev_data, &opts);
    }

    MG_DEBUG(("%lu %.*s %.*s -> %.*s", c->id, (int) hm->method.len,
           hm->method.buf, (int) hm->uri.len, hm->uri.buf, (int) 3,
          &c->send.buf[9]));

  }
}


//
// MQTT related functions
//
static void subscribe(struct mg_connection *c, struct mg_str topic) {
  struct mg_mqtt_opts opts = {};
  memset(&opts, 0, sizeof(opts));
  opts.topic = topic;
  opts.qos = 1;
  mg_mqtt_sub(c, &opts);
  MG_INFO(("%lu SUBSCRIBED to %.*s", c->id, topic.len, topic.buf));
}

static void publish(struct mg_connection *c, struct mg_str topic,
                    struct mg_str message) {
  struct mg_mqtt_opts opts = {};
  memset(&opts, 0, sizeof(opts));
  opts.topic = topic;
  opts.message = message;
  opts.qos = 1;
  mg_mqtt_pub(c, &opts);
  MG_DEBUG(("%lu PUBLISHED %.*s -> %.*s", c->id, topic.len, topic.buf,
            message.len, message.buf));
}


// This function gets called for every received MQTT message,
// that is, actual application data arriving on a topic we have subscribed to
//
void mqtt_on_message(struct mg_connection *c, struct mg_str topic,
                          struct mg_str data) {
  char tmp[256];
  struct mg_iobuf io = {tmp, sizeof(tmp), 0, sizeof(tmp)};
  // Print received data, trim message to 128 bytes
  MG_DEBUG(("MQTT MESSAGE %.*s -> %.*s",  topic.len, topic.buf,
            data.len > 128 ? 128 : data.len, data.buf));

  io.len = mg_snprintf(tmp, sizeof(tmp), "%lu got %lu bytes on %.*s", c->id,
                       data.len, topic.len, topic.buf);

  // TBD publish(c, mg_str(TX_TOPIC), mg_str_n(tmp, io.len));
}

// This function is called on every control MQTT message
void mqtt_on_cmd(struct mg_connection *c, struct mg_mqtt_message *mm) {
  /*
  CONNACK	2	0x02
  PUBACK	4	0x04
  SUBACK	9	0x09
  PINGRESP	13	0x0D
  */
  MG_DEBUG(("MQTT CMD %d", mm->cmd));
}


void mqtt_on_connect(struct mg_connection *c, int code) {
  MG_DEBUG(("MQTT OPEN code %d", code));
  SETTINGS_T * settings = get_settings();
  subscribe(c, mg_str(settings->mqtt_config_topic));
}

static void mqtt_event_handler(struct mg_connection *c, int ev, void *ev_data) {
  if (ev == MG_EV_ERROR) {
    MG_INFO(("MQTT connection error: %s", (char *) ev_data));
  } else if (ev == MG_EV_MQTT_OPEN) {
    mqtt_on_connect(c, *(int *) ev_data);
  } else if (ev == MG_EV_MQTT_CMD) {
    mqtt_on_cmd(c, ev_data);
  } else if (ev == MG_EV_MQTT_MSG) {
    MG_INFO(("MQTT MSG\n"));
    struct mg_mqtt_message *mm = (struct mg_mqtt_message *) ev_data;
    mqtt_on_message(c, mm->topic, mm->data);
  } else if (ev == MG_EV_CLOSE) {
    MG_INFO(("MQTT CLOSING\n"));
    g_mqtt_conn = NULL;
  }
}


// This function creates MQTT server connection
struct mg_connection *mqtt_connect(void * param, mg_event_handler_t fn) {
  SETTINGS_T * settings = get_settings();
  struct mg_mgr *mgr = (struct mg_mgr *) param;
  struct mg_connection *c;
  struct mg_mqtt_opts opts;
  memset(&opts, 0, sizeof(opts));
  opts.client_id = mg_str(device_name);
  opts.user = mg_str(settings->mqtt_user);
  opts.pass = mg_str(settings->mqtt_pwd);
  opts.clean = true;
  opts.keepalive = 60;
  char url[64];
  snprintf(url, sizeof(url), "mqtt://%s:%d", settings->mqtt_host, settings->mqtt_port);
  c = mg_mqtt_connect(mgr, url, &opts, fn, NULL);
  return c;
}


static void mqtt_connect_timer(void *param) {
  if (g_mqtt_conn == NULL) {
    MG_INFO(("MQTT connecting...\n"));
    g_mqtt_conn = mqtt_connect(param, mqtt_event_handler);
  } else {
    mg_mqtt_ping(g_mqtt_conn); // keep the connection alive
  }
}

static void mqtt_publish_timer(void *c) {
  SETTINGS_T * settings = get_settings();
  if (g_mqtt_conn) {
    char buf[255];
    mg_snprintf(buf, sizeof(buf), "{%m:%u, %m:%.3f, %m:%llu}\n",
                MG_ESC("ADC"), get_adc_raw(),
                MG_ESC("voltage"), get_adc_voltage(),
                MG_ESC("timestamp"), mg_now());
    publish(g_mqtt_conn, mg_str(settings->mqtt_sensor_topic), mg_str(buf));
    json_copy_status(buf, sizeof(buf), c);
    publish(g_mqtt_conn, mg_str(settings->mqtt_state_topic), mg_str(buf));
  }
}

static void timer_sntp_fn(void *param) {  // SNTP timer function. Sync up time
  mg_sntp_connect(param, "udp://time.google.com:123", NULL, NULL);
}

void net_init(struct mg_mgr *mgr) {
  SETTINGS_T * settings = get_settings();
  mg_http_listen(mgr, HTTP_URL, http_handler, NULL);
  if (!wifi_ap_mode) {
    MG_INFO(("Connecting to WiFi SSID: %s Pwd: %s\n", settings->wifi_ssid, settings->wifi_pwd));
    if (settings->mqtt_pint > 0) {
      mg_timer_add(mgr, 20 * 1000, MG_TIMER_REPEAT, mqtt_connect_timer, mgr);
      mg_timer_add(mgr, settings->mqtt_pint * 1000, MG_TIMER_REPEAT, mqtt_publish_timer, mgr);
    }
    mg_timer_add(mgr, 30 * 1000,  MG_TIMER_ONCE, timer_sntp_fn, mgr); // wait a bit before first SNTP sync, to let WiFi connect and stabilize
    mg_timer_add(mgr, 86400 * 1000,  MG_TIMER_REPEAT, timer_sntp_fn, mgr); // resync SNTP every 24 hours
  }
}
