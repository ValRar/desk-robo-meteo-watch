#ifndef SETTINGS_SERVICE_H
#define SETTINGS_SERVICE_H

#include <WebServer.h>
#include <functional>

#define SETTINGS_ADDRESS 128

namespace settings
{
    struct settings_t
    {
        int32_t gmt_offset_hours;
        char ntp_url[128];
        float latitude;
        float longitude;
    };
    class service
    {
    private:
        const char *_settings_page;
        const char* _style_css;
        WebServer _server;
        settings_t _settings;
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
        void begin();
        void stop();
        void tick();
    };

} // namespace settings

#endif