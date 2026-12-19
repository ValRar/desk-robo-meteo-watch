#include <WiFi.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include "data_storage.h"
#include "settings_service.h"

using namespace settings;

service::service(const char *settings_page, const char *style_css, const settings_t *initial_settings) : _settings_page(settings_page), _style_css(style_css),
                                                                                                         _server(), _settings(), _openweather_api_key(), _sleep_timeout(), _brightness(), _sleep_schedule(), _night_mode(),
                                                                                                         _settings_change_handler(nullptr)
{
    memcpy(&_settings, initial_settings, sizeof(settings_t));
    _sleep_timeout.seconds = SLEEP_TIMEOUT_DEFAULT_S;
    _brightness.value = BRIGHTNESS_DEFAULT;
    _sleep_schedule.start_hour = SLEEP_SCHEDULE_START_DEFAULT_H;
    _sleep_schedule.end_hour = SLEEP_SCHEDULE_END_DEFAULT_H;
    _night_mode.enabled = NIGHT_MODE_DEFAULT;
}
service::~service()
{
}
void service::begin()
{
    data_storage::read(SETTINGS_ADDRESS, &_settings);
    data_storage::read(OPENWEATHER_API_KEY_ADDRESS, &_openweather_api_key);
    data_storage::read(SLEEP_TIMEOUT_ADDRESS, &_sleep_timeout);
    data_storage::read(BRIGHTNESS_ADDRESS, &_brightness);
    data_storage::read(SLEEP_SCHEDULE_ADDRESS, &_sleep_schedule);
    data_storage::read(NIGHT_MODE_ADDRESS, &_night_mode);
    _openweather_api_key.value[sizeof(_openweather_api_key.value) - 1] = '\0';
    MDNS.begin("tinyrobot");
    MDNS.addService("_http", "_tcp", 80);
    _server.on("/", [this]()
               { _server.send(200, "text/html", _settings_page); });
    _server.on("/save", [this]()
               { _save_request_handler(); });
    _server.on("/style.css", [this]()
               { this->_server.send(200, "text/css", this->_style_css); });
    _server.on("/read", [this]()
               { _read_request_handler(); });
    _server.begin();
}
void service::stop()
{
    _server.stop();
    _server.close();
    MDNS.end();
}
void service::tick()
{
    _server.handleClient();
}
void service::_wifi_event_handler(WiFiEvent_t event)
{
    switch (event)
    {
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        _server.begin();
        break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        _server.close();
        _server.stop();
    default:
        break;
    }
}
void service::_save_request_handler()
{
    if (_server.method() != HTTP_POST)
    {
        _server.send(400, "text/plain", "Unsupported http method!");
        return;
    }
    if (!_server.hasArg("plain"))
    {
        _server.send(400, "text/plain", "JSON object not provided!");
        return;
    }
    String raw_json = _server.arg("plain");
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, raw_json);
    if (err)
    {
        log_e("Deserialization failed with error: %d, %s", err.code(), err.c_str());
        _server.send(500, "text/plain", "Deserialization error!");
        return;
    }
    _server.send(204, "", "");
    _settings.gmt_offset_hours = doc["gmt_offset_hours"];
    strcpy(_settings.ntp_url, doc["ntp_url"]);
    _settings.latitude = doc["latitude"];
    _settings.longitude = doc["longitude"];
    data_storage::write(SETTINGS_ADDRESS, &_settings);
    strlcpy(_openweather_api_key.value, doc["openweather_api_key"] | "", sizeof(_openweather_api_key.value));
    data_storage::write(OPENWEATHER_API_KEY_ADDRESS, &_openweather_api_key);
    int32_t sleep_timeout_s = doc["sleep_timeout_s"] | SLEEP_TIMEOUT_DEFAULT_S;
    _sleep_timeout.seconds = constrain(sleep_timeout_s, 0, SLEEP_TIMEOUT_MAX_S);
    data_storage::write(SLEEP_TIMEOUT_ADDRESS, &_sleep_timeout);
    int32_t brightness = doc["brightness"] | BRIGHTNESS_DEFAULT;
    _brightness.value = constrain(brightness, BRIGHTNESS_MIN, 255);
    data_storage::write(BRIGHTNESS_ADDRESS, &_brightness);
    int32_t start_hour = doc["sleep_start_hour"] | SLEEP_SCHEDULE_START_DEFAULT_H;
    int32_t end_hour = doc["sleep_end_hour"] | SLEEP_SCHEDULE_END_DEFAULT_H;
    _sleep_schedule.start_hour = constrain(start_hour, 0, 23);
    _sleep_schedule.end_hour = constrain(end_hour, 0, 23);
    data_storage::write(SLEEP_SCHEDULE_ADDRESS, &_sleep_schedule);
    _night_mode.enabled = (doc["night_mode"] | NIGHT_MODE_DEFAULT) ? 1 : 0;
    data_storage::write(NIGHT_MODE_ADDRESS, &_night_mode);
    if (_settings_change_handler != nullptr)
        _settings_change_handler(&_settings);
}
void service::_read_request_handler()
{
    char payload_buf[1024];
    if (_server.method() != HTTP_GET)
    {
        _server.send(400, "text/plain", "Unsupported http method!");
        return;
    }
    JsonDocument doc;
    doc["gmt_offset_hours"] = _settings.gmt_offset_hours;
    doc["ntp_url"] = _settings.ntp_url;
    doc["latitude"] = _settings.latitude;
    doc["longitude"] = _settings.longitude;
    doc["openweather_api_key"] = _openweather_api_key.value;
    doc["sleep_timeout_s"] = _sleep_timeout.seconds;
    doc["brightness"] = _brightness.value;
    doc["sleep_start_hour"] = _sleep_schedule.start_hour;
    doc["sleep_end_hour"] = _sleep_schedule.end_hour;
    doc["night_mode"] = _night_mode.enabled != 0;
    serializeJson(doc, payload_buf);
    _server.send(200, "application/json", payload_buf);
}
