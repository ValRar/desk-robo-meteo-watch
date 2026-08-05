#include <WiFi.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include "data_storage.h"
#include "settings_service.h"

using namespace settings;

service::service(const char *settings_page, const char *style_css, const settings_t *initial_settings) : _settings_page(settings_page), _style_css(style_css),
                                                                                                         _server(), _settings(),
                                                                                                         _settings_change_handler(nullptr)
{
    memcpy(&_settings, initial_settings, sizeof(settings_t));
}
service::~service()
{
}
void service::begin()
{
    data_storage::read(SETTINGS_ADDRESS, &_settings);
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
    serializeJson(doc, payload_buf);
    _server.send(200, "application/json", payload_buf);
}
