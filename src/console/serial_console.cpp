#include "console/serial_console.h"

#if defined(ARDUINO)

#include <Arduino.h>

#include <cstring>

namespace console
{
    namespace
    {
        char line_[128]{};
        std::uint8_t length_ = 0;

        void print_status(net::WifiManager &wifi) noexcept
        {
            const char *link = "offline";
            if (wifi.link() == net::Link::connecting)
                link = "connecting";
            else if (wifi.link() == net::Link::online)
                link = "online";
            else if (wifi.link() == net::Link::failed)
                link = "failed";

            Serial.printf("wifi=%s ssid=%s ip=%s saved=%d networks=%u\n",
                          link, wifi.ssid(), wifi.ip(), wifi.has_saved() ? 1 : 0,
                          static_cast<unsigned>(wifi.count()));
        }

        input::Key parse_key(const char *name) noexcept
        {
            if (std::strcmp(name, "forward") == 0)
                return input::Key::forward;
            if (std::strcmp(name, "backward") == 0)
                return input::Key::backward;
            if (std::strcmp(name, "confirm") == 0 || std::strcmp(name, "ok") == 0)
                return input::Key::confirm;
            if (std::strcmp(name, "back") == 0)
                return input::Key::back;
            return input::Key::none;
        }

        void execute(char *line, input::Buttons &buttons, net::WifiManager &wifi) noexcept
        {
            char *save = nullptr;
            char *command = strtok_r(line, " ", &save);
            if (command == nullptr)
                return;

            if (std::strcmp(command, "key") == 0)
            {
                char *name = strtok_r(nullptr, " ", &save);
                if (name != nullptr)
                    buttons.inject(parse_key(name));
                return;
            }

            if (std::strcmp(command, "keys") == 0)
            {
                Serial.printf("keys active=%s K1=%d K2=%d K3=%d K4=%d",
                              buttons.active_high() ? "high" : "low",
                              buttons.raw_high(input::Key::forward) ? 1 : 0,
                              buttons.raw_high(input::Key::backward) ? 1 : 0,
                              buttons.raw_high(input::Key::confirm) ? 1 : 0,
                              buttons.raw_high(input::Key::back) ? 1 : 0);
                Serial.println();
                return;
            }

            if (std::strcmp(command, "status") == 0)
            {
                print_status(wifi);
                return;
            }

            if (std::strcmp(command, "wifi") != 0)
            {
                Serial.println("key forward|backward|confirm|back | keys | wifi <ssid> [pass] | wifi on|off | status");
                return;
            }

            char *ssid = strtok_r(nullptr, " ", &save);
            if (ssid == nullptr)
            {
                print_status(wifi);
                return;
            }

            if (std::strcmp(ssid, "off") == 0)
            {
                wifi.disconnect();
                Serial.println("wifi off");
                return;
            }

            if (std::strcmp(ssid, "on") == 0)
            {
                wifi.connect_saved();
                Serial.println("wifi on");
                return;
            }

            char *password = strtok_r(nullptr, " ", &save);
            if (wifi.set_credentials(ssid, password != nullptr ? password : ""))
                Serial.println("wifi saved");
            else
                Serial.println("wifi invalid");
        }
    }

    void begin() noexcept
    {
        line_[0] = '\0';
        length_ = 0;
    }

    void update(input::Buttons &buttons, net::WifiManager &wifi) noexcept
    {
        while (Serial.available() > 0)
        {
            const char c = static_cast<char>(Serial.read());
            if (c == '\n' || c == '\r')
            {
                if (length_ == 0)
                    continue;
                line_[length_] = '\0';
                length_ = 0;
                execute(line_, buttons, wifi);
                continue;
            }

            if (length_ < sizeof(line_) - 1)
                line_[length_++] = c;
        }
    }
}

#else

namespace console
{
    void begin() noexcept {}
    void update(input::Buttons &, net::WifiManager &) noexcept {}
}

#endif
