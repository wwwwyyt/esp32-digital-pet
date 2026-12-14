#include "net/provisioner.h"

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_random.h>

#include <cstdio>
#include <cstring>

#include "net/panel_page.h"
#include "net/provision_page.h"
#include "net/wifi_manager.h"

namespace net
{
    namespace
    {
        constexpr std::uint8_t kPasswordLength = 8;
        constexpr char kPasswordAlphabet[] = "abcdefghjkmnpqrstuvwxyz23456789";

        void copy_text(char *dst, std::uint16_t size, const char *src) noexcept
        {
            if (dst == nullptr || size == 0)
                return;
            if (src == nullptr)
            {
                dst[0] = '\0';
                return;
            }
            std::strncpy(dst, src, static_cast<std::size_t>(size) - 1);
            dst[size - 1] = '\0';
        }


        void append_json_string(String &out, const char *text) noexcept
        {
            out += static_cast<char>(34);
            if (text != nullptr)
            {
                for (const char *p = text; *p != 0; ++p)
                {
                    const unsigned char c = static_cast<unsigned char>(*p);
                    if (c == 34)
                    {
                        out += static_cast<char>(92);
                        out += static_cast<char>(34);
                    }
                    else if (c == 92)
                    {
                        out += static_cast<char>(92);
                        out += static_cast<char>(92);
                    }
                    else if (c == 10)
                    {
                        out += static_cast<char>(92);
                        out += 'n';
                    }
                    else if (c == 13)
                    {
                        out += static_cast<char>(92);
                        out += 'r';
                    }
                    else if (c == 9)
                    {
                        out += static_cast<char>(92);
                        out += 't';
                    }
                    else if (c < 32)
                    {
                        char escape[8];
                        std::snprintf(escape, sizeof(escape), "%c%c%04X", 92, 'u', c);
                        out += escape;
                    }
                    else
                    {
                        out += static_cast<char>(c);
                    }
                }
            }
            out += static_cast<char>(34);
        }

        String html_escape(const char *text) noexcept
        {
            String out;
            for (const char *p = text; *p != '\0'; ++p)
            {
                switch (*p)
                {
                case '&':
                    out += F("&amp;");
                    break;
                case '<':
                    out += F("&lt;");
                    break;
                case '>':
                    out += F("&gt;");
                    break;
                case '"':
                    out += F("&quot;");
                    break;
                case '\'':
                    out += F("&#39;");
                    break;
                default:
                    out += *p;
                    break;
                }
            }
            return out;
        }
    }

    void Provisioner::begin(WifiManager &wifi, PanelSource &panel) noexcept
    {
        wifi_ = &wifi;
        panel_ = &panel;
        if (ap_)
            return;
        start_ap();
    }

    void Provisioner::update(std::uint32_t now_ms) noexcept
    {
        if (!server_started_)
            return;

        if (ap_)
            dns_.processNextRequest();
        server_.handleClient();
        now_ms = millis();

        if (wifi_ != nullptr)
        {
            const bool online = wifi_->link() == Link::online;
            if (online && !mdns_started_)
            {
                if (MDNS.begin("pet"))
                {
                    MDNS.addService("http", "tcp", 80);
                    mdns_started_ = true;
                    Serial.printf("panel http://pet.local/panel ip=%s", wifi_->ip()); Serial.println();
                }
            }
            else if (!online && mdns_started_)
            {
                MDNS.end();
                mdns_started_ = false;
            }
        }

        if (ap_ && state_ != State::connected && now_ms >= started_ms_ &&
            now_ms - started_ms_ > kTimeoutMs)
        {
            state_ = State::timeout;
            stop_ap();
            return;
        }

        if (!submitted_ || wifi_ == nullptr)
            return;

        const Link link = wifi_->link();
        if (link == Link::online)
        {
            if (state_ != State::connected)
            {
                state_ = State::connected;
                connected_ms_ = now_ms;
            }
            if (ap_ && now_ms >= connected_ms_ && now_ms - connected_ms_ > 5000u)
                stop_ap();
        }
        else if (link == Link::failed)
        {
            state_ = State::failed;
        }
    }

    void Provisioner::stop() noexcept
    {
        if (ap_)
            stop_ap();
        state_ = State::idle;
    }

    const char *Provisioner::state_text() const noexcept
    {
        switch (state_)
        {
        case State::waiting:
            return "等待手机";
        case State::connecting:
            return "连接中";
        case State::connected:
            return "配网成功";
        case State::failed:
            return "连接失败";
        case State::timeout:
            return "配网超时";
        default:
            return "未启动";
        }
    }

    const char *Provisioner::station_ip() const noexcept
    {
        if (wifi_ == nullptr)
            return "0.0.0.0";
        return wifi_->ip();
    }

    void Provisioner::start_ap() noexcept
    {
        WiFi.setAutoReconnect(false);
        if (wifi_ != nullptr)
            wifi_->disconnect();
        WiFi.mode(WIFI_AP_STA);
        scan_count_ = 0;

        const std::uint64_t mac = ESP.getEfuseMac();
        std::snprintf(ssid_, sizeof(ssid_), "Pet-%04X",
                      static_cast<unsigned>(mac & 0xFFFFu));

        for (std::uint8_t i = 0; i < kPasswordLength; ++i)
            pass_[i] = kPasswordAlphabet[esp_random() % (sizeof(kPasswordAlphabet) - 1)];
        pass_[kPasswordLength] = '\0';

        WiFi.softAP(ssid_, pass_);

        const IPAddress address = WiFi.softAPIP();
        std::snprintf(ip_, sizeof(ip_), "%u.%u.%u.%u",
                      static_cast<unsigned>(address[0]), static_cast<unsigned>(address[1]),
                      static_cast<unsigned>(address[2]), static_cast<unsigned>(address[3]));

        std::snprintf(qr_, sizeof(qr_), "WIFI:T:WPA;S:%s;P:%s;;", ssid_, pass_);
        Serial.printf("provision ap %s ip %s", ssid_, ip_); Serial.println();

        dns_.start(53, "*", address);

        if (!handlers_ready_)
        {
            server_.on("/", HTTP_GET, [this]() { handle_root(); });
            server_.on("/save", HTTP_POST, [this]() { handle_save(); });
            server_.on("/status", HTTP_GET, [this]() { handle_status(); });
            server_.on("/scan", HTTP_GET, [this]() { handle_scan(); });
            server_.on("/panel", HTTP_GET, [this]() { handle_panel(); });
            server_.on("/api/state", HTTP_GET, [this]() { handle_state(); });
            server_.on("/api/key", HTTP_POST, [this]() { handle_key(); });
            server_.onNotFound([this]() { handle_not_found(); });
            handlers_ready_ = true;
        }

        if (!server_started_)
        {
            server_.begin();
            server_started_ = true;
        }

        ap_ = true;
        submitted_ = false;
        state_ = State::waiting;
        started_ms_ = millis();
        connected_ms_ = 0;
    }

    void Provisioner::stop_ap() noexcept
    {
        dns_.stop();
        WiFi.softAPdisconnect(true);
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(true);
        ap_ = false;

        if (wifi_ != nullptr && wifi_->link() != Link::online)
            wifi_->connect_saved();
    }

    void Provisioner::refresh_scan() noexcept
    {
        scan_count_ = 0;
        const int found = WiFi.scanNetworks(false, true);

        for (int i = 0; i < found && scan_count_ < kMaxScan; ++i)
        {
            const String name = WiFi.SSID(i);
            if (name.length() == 0)
                continue;

            const std::int16_t rssi = static_cast<std::int16_t>(WiFi.RSSI(i));
            bool duplicate = false;
            for (std::uint8_t j = 0; j < scan_count_; ++j)
            {
                if (std::strcmp(scan_[j].ssid, name.c_str()) != 0)
                    continue;
                duplicate = true;
                if (rssi > scan_[j].rssi)
                    scan_[j].rssi = rssi;
                break;
            }
            if (duplicate)
                continue;

            Scan &item = scan_[scan_count_];
            copy_text(item.ssid, sizeof(item.ssid), name.c_str());
            item.rssi = rssi;
            item.secured = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
            ++scan_count_;
        }

        WiFi.scanDelete();

        for (std::uint8_t i = 1; i < scan_count_; ++i)
        {
            Scan key = scan_[i];
            std::int8_t j = static_cast<std::int8_t>(i) - 1;
            while (j >= 0 && scan_[j].rssi < key.rssi)
            {
                scan_[j + 1] = scan_[j];
                --j;
            }
            scan_[j + 1] = key;
        }
    }

    void Provisioner::handle_root() noexcept
    {
        String options;
        if (scan_count_ == 0)
        {
            options += F("<option value=\"\">未发现网络，可手动输入或扫描</option>");
        }
        else
        {
            for (std::uint8_t i = 0; i < scan_count_; ++i)
            {
                const String name = html_escape(scan_[i].ssid);
                options += F("<option value=\"");
                options += name;
                options += F("\">");
                options += name;
                if (scan_[i].secured)
                    options += F(" [加密]");
                options += F("</option>");
            }
        }

        String page = FPSTR(kProvisionPage);
        page.replace("%OPTIONS%", options);
        server_.send(200, "text/html; charset=utf-8", page);
    }

    void Provisioner::handle_save() noexcept
    {
        String manual = server_.arg("manual");
        manual.trim();
        String ssid = manual.length() > 0 ? manual : server_.arg("ssid");
        ssid.trim();
        const String password = server_.arg("pass");

        String error;
        if (ssid.length() == 0)
            error = F("请输入 Wi-Fi 名称");
        else if (ssid.length() > 32)
            error = F("Wi-Fi 名称过长");
        else if (password.length() > 64)
            error = F("密码过长");
        else if (wifi_ == nullptr || !wifi_->set_credentials(ssid.c_str(), password.c_str()))
            error = F("保存失败");

        if (error.length() > 0)
        {
            String body = F("{\"ok\":false,\"message\":\"");
            body += error;
            body += F("\"}");
            server_.send(200, "application/json", body);
            return;
        }

        submitted_ = true;
        state_ = State::connecting;
        started_ms_ = millis();
        connected_ms_ = 0;
        Serial.printf("provision save ssid=%s", ssid.c_str()); Serial.println();
        server_.send(200, "application/json", "{\"ok\":true}");
    }

    void Provisioner::handle_status() noexcept
    {
        const char *code = "waiting";
        switch (state_)
        {
        case State::connecting:
            code = "connecting";
            break;
        case State::connected:
            code = "connected";
            break;
        case State::failed:
            code = "failed";
            break;
        case State::timeout:
            code = "timeout";
            break;
        default:
            break;
        }

        const char *ip = state_ == State::connected ? station_ip() : ip_;
        char body[128];
        std::snprintf(body, sizeof(body), "{\"state\":\"%s\",\"ip\":\"%s\"}", code, ip);
        server_.send(200, "application/json", body);
    }

    void Provisioner::handle_scan() noexcept
    {
        refresh_scan();
        server_.sendHeader("Location", "/", true);
        server_.send(302, "text/plain", "");
    }

    void Provisioner::handle_not_found() noexcept
    {
        const char *host = ap_ ? ip_ : (wifi_ != nullptr ? wifi_->ip() : ip_);
        String location = F("http://");
        location += host;
        location += '/';
        server_.sendHeader("Location", location, true);
        server_.send(302, "text/plain", "");
    }

    void Provisioner::handle_panel() noexcept
    {
        String page = FPSTR(kPanelPage);
        server_.send(200, "text/html; charset=utf-8", page);
    }

    void Provisioner::handle_state() noexcept
    {
        if (panel_ == nullptr)
        {
            server_.send(503, "application/json", "{\"error\":\"panel unavailable\"}");
            return;
        }

        const ui::Snapshot state = panel_->snapshot();
        String json = F("{\"screen\":");
        append_json_string(json, state.screen);
        json += F(",\"title\":");
        append_json_string(json, state.title);
        json += F(",\"status\":");
        append_json_string(json, state.status);
        json += F(",\"notice\":");
        append_json_string(json, state.notice);

        char number[4];
        std::snprintf(number, sizeof(number), "%u", static_cast<unsigned>(state.count));
        json += F(",\"count\":");
        json += number;
        std::snprintf(number, sizeof(number), "%u", static_cast<unsigned>(state.selected));
        json += F(",\"selected\":");
        json += number;

        json += F(",\"items\":[");
        for (std::uint8_t i = 0; i < state.count; ++i)
        {
            if (i > 0)
                json += ',';
            append_json_string(json, state.items[i]);
        }

        json += F("],\"secured\":[");
        for (std::uint8_t i = 0; i < state.count; ++i)
        {
            if (i > 0)
                json += ',';
            json += state.secured[i] ? F("true") : F("false");
        }

        json += F("],\"online\":");
        json += (wifi_ != nullptr && wifi_->link() == Link::online) ? F("true") : F("false");
        json += F(",\"provisioning\":");
        json += ap_ ? F("true") : F("false");
        json += F(",\"ip\":");
        append_json_string(json, wifi_ != nullptr ? wifi_->ip() : "0.0.0.0");
        json += '}';
        server_.send(200, "application/json", json);
    }

    void Provisioner::handle_key() noexcept
    {
        if (!server_.hasArg("k") || panel_ == nullptr)
        {
            server_.send(400, "application/json", "{\"ok\":false}");
            return;
        }

        const String name = server_.arg("k");
        input::Key key = input::Key::none;
        if (name == "up")
            key = input::Key::up;
        else if (name == "down")
            key = input::Key::down;
        else if (name == "left")
            key = input::Key::left;
        else if (name == "right")
            key = input::Key::right;
        else if (name == "ok" || name == "confirm")
            key = input::Key::confirm;

        if (key == input::Key::none)
        {
            server_.send(400, "application/json", "{\"ok\":false}");
            return;
        }

        panel_->inject(key);
        server_.send(200, "application/json", "{\"ok\":true}");
    }

}
