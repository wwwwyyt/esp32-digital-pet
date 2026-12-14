#include "net/provisioner.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_random.h>

#include <cstdio>
#include <cstring>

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

    void Provisioner::begin(WifiManager &wifi) noexcept
    {
        wifi_ = &wifi;
        if (ap_)
            return;
        start_ap();
    }

    void Provisioner::update(std::uint32_t now_ms) noexcept
    {
        if (!ap_)
            return;

        dns_.processNextRequest();
        server_.handleClient();
        now_ms = millis();

        if (state_ != State::connected && now_ms >= started_ms_ &&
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
            if (now_ms >= connected_ms_ && now_ms - connected_ms_ > 5000u)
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

        dns_.start(53, "*", address);

        if (!handlers_ready_)
        {
            server_.on("/", HTTP_GET, [this]() { handle_root(); });
            server_.on("/save", HTTP_POST, [this]() { handle_save(); });
            server_.on("/status", HTTP_GET, [this]() { handle_status(); });
            server_.on("/scan", HTTP_GET, [this]() { handle_scan(); });
            server_.onNotFound([this]() { handle_not_found(); });
            handlers_ready_ = true;
        }

        server_.begin();

        ap_ = true;
        submitted_ = false;
        state_ = State::waiting;
        started_ms_ = millis();
        connected_ms_ = 0;
    }

    void Provisioner::stop_ap() noexcept
    {
        server_.stop();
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
        String location = F("http://");
        location += ip_;
        location += '/';
        server_.sendHeader("Location", location, true);
        server_.send(302, "text/plain", "");
    }
}
