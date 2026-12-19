#ifndef SETTINGS_SERVICE_H
#define SETTINGS_SERVICE_H

#include <WebServer.h>
#include <functional>

#define SETTINGS_ADDRESS 128
#define OPENWEATHER_API_KEY_ADDRESS 384
#define SLEEP_TIMEOUT_ADDRESS 456
#define SLEEP_TIMEOUT_DEFAULT_S 60
#define SLEEP_TIMEOUT_MAX_S 86400
#define BRIGHTNESS_ADDRESS 464
#define BRIGHTNESS_DEFAULT 207
#define BRIGHTNESS_MIN 16
#define SLEEP_SCHEDULE_ADDRESS 472
#define SLEEP_SCHEDULE_START_DEFAULT_H 21
#define SLEEP_SCHEDULE_END_DEFAULT_H 7
#define NIGHT_MODE_ADDRESS 480
#define NIGHT_MODE_DEFAULT 1

namespace settings
{
    struct settings_t
    {
        int32_t gmt_offset_hours;
        char ntp_url[128];
        float latitude;
        float longitude;
    };
    struct openweather_api_key_t
    {
        char value[65];
    };
    struct sleep_timeout_t
    {
        uint32_t seconds;
    };
    struct brightness_t
    {
        uint8_t value;
    };
    struct sleep_schedule_t
    {
        uint8_t start_hour;
        uint8_t end_hour;
    };
    struct night_mode_t
    {
        uint8_t enabled;
    };
    class service
    {
    private:
        const char *_settings_page;
        const char* _style_css;
        WebServer _server;
        settings_t _settings;
        openweather_api_key_t _openweather_api_key;
        sleep_timeout_t _sleep_timeout;
        brightness_t _brightness;
        sleep_schedule_t _sleep_schedule;
        night_mode_t _night_mode;
        std::function<void(const settings_t *)> _settings_change_handler;
        void _save_request_handler();
        void _read_request_handler();
        void _wifi_event_handler(WiFiEvent_t event);
    public:
        service(const char *settings_page, const char* style_css, const settings_t *initial_settings);
        ~service();
        inline void set_settings_change_handler(std::function<void(const settings_t *)> handler)
        {
            _settings_change_handler = handler;
        }
        inline const settings_t* get() {
            return &_settings;
        }
        inline const char* get_openweather_api_key() {
            return _openweather_api_key.value;
        }
        inline uint32_t get_sleep_timeout_s() {
            return _sleep_timeout.seconds;
        }
        inline bool get_night_mode_enabled() {
            return _night_mode.enabled != 0;
        }
        inline uint8_t get_sleep_start_hour() {
            return _sleep_schedule.start_hour;
        }
        inline uint8_t get_sleep_end_hour() {
            return _sleep_schedule.end_hour;
        }
        inline uint8_t get_brightness() {
            return max<uint8_t>(_brightness.value, BRIGHTNESS_MIN);
        }
        inline bool has_active_connection() {
            return _server.client().connected();
        }
        void begin();
        void stop();
        void tick();
    };

} // namespace settings

#endif