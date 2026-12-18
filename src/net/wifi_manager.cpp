#include "net/wifi_manager.h"

#if defined(ARDUINO)

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>

#include <cstring>

namespace net
{
    namespace
    {
        constexpr std::uint32_t kRetryMinMs = 5000;
        constexpr std::uint32_t kRetryMaxMs = 30000;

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
    }

    void WifiManager::begin() noexcept
    {
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(true);
        load();
        auto_connect_ = true;
        retry_delay_ms_ = kRetryMinMs;
        retry_scheduled_ = false;
        if (saved_)
            start(saved_ssid_, saved_pass_);
    }

    void WifiManager::update(std::uint32_t now_ms) noexcept
    {
        if (scanning_)
        {
            const int found = WiFi.scanComplete();
            if (found >= 0)
            {
                collect(static_cast<std::uint16_t>(found));
                scanning_ = false;
                WiFi.scanDelete();
            }
            else if (found == -2)
            {
                scanning_ = false;
            }
        }

        if (link_ == Link::connecting)
        {
            if (WiFi.status() == WL_CONNECTED)
            {
                link_ = Link::online;
                copy_text(current_ssid_, sizeof(current_ssid_), WiFi.SSID().c_str());
                update_ip();
                retry_scheduled_ = false;
                retry_delay_ms_ = kRetryMinMs;
            }
            else if (now_ms >= connect_ms_ && now_ms - connect_ms_ > 15000u)
            {
                link_ = Link::failed;
                WiFi.disconnect();
                schedule_retry(now_ms);
            }
            return;
        }

        if (WiFi.status() == WL_CONNECTED)
        {
            if (link_ != Link::online)
            {
                link_ = Link::online;
                copy_text(current_ssid_, sizeof(current_ssid_), WiFi.SSID().c_str());
                update_ip();
            }
            retry_scheduled_ = false;
            retry_delay_ms_ = kRetryMinMs;
            return;
        }

        if (link_ == Link::online)
        {
            link_ = Link::offline;
            copy_text(ip_, sizeof(ip_), "0.0.0.0");
            schedule_retry(now_ms);
            return;
        }

        if (auto_connect_ && saved_ && !scanning_)
        {
            if (!retry_scheduled_)
            {
                schedule_retry(now_ms);
            }
            else if (static_cast<std::int32_t>(now_ms - retry_at_ms_) >= 0)
            {
                start(saved_ssid_, saved_pass_);
            }
        }
    }

    void WifiManager::request_scan() noexcept
    {
        if (scanning_)
            return;
        WiFi.scanDelete();
        count_ = 0;
        WiFi.scanNetworks(true);
        scanning_ = true;
    }

    Connect WifiManager::connect(std::uint8_t index) noexcept
    {
        if (index >= count_)
            return Connect::failed;

        char ssid[33];
        copy_text(ssid, sizeof(ssid), aps_[index].ssid);

        if (aps_[index].secured)
        {
            if (!saved_ || std::strcmp(saved_ssid_, ssid) != 0)
                return Connect::need_password;
            start(ssid, saved_pass_);
        }
        else
        {
            start(ssid, nullptr);
        }
        auto_connect_ = true;
        retry_scheduled_ = false;
        retry_delay_ms_ = kRetryMinMs;
        return Connect::started;
    }

    void WifiManager::connect_saved() noexcept
    {
        auto_connect_ = true;
        retry_scheduled_ = false;
        retry_delay_ms_ = kRetryMinMs;
        if (saved_)
            start(saved_ssid_, saved_pass_);
    }

    void WifiManager::disconnect() noexcept
    {
        WiFi.disconnect(false);
        link_ = Link::offline;
        auto_connect_ = false;
        retry_scheduled_ = false;
        current_ssid_[0] = '\0';
        copy_text(ip_, sizeof(ip_), "0.0.0.0");
    }

    bool WifiManager::set_credentials(const char *ssid, const char *password) noexcept
    {
        if (ssid == nullptr || ssid[0] == '\0')
            return false;

        copy_text(saved_ssid_, sizeof(saved_ssid_), ssid);
        copy_text(saved_pass_, sizeof(saved_pass_), password != nullptr ? password : "");
        saved_ = true;
        save();
        auto_connect_ = true;
        retry_scheduled_ = false;
        retry_delay_ms_ = kRetryMinMs;
        start(saved_ssid_, saved_pass_);
        return true;
    }

    void WifiManager::load() noexcept
    {
        Preferences prefs;
        if (!prefs.begin("petnet", true))
            return;

        String ssid = prefs.getString("ssid", "");
        String pass = prefs.getString("pass", "");
        prefs.end();

        if (ssid.length() == 0)
            return;

        copy_text(saved_ssid_, sizeof(saved_ssid_), ssid.c_str());
        copy_text(saved_pass_, sizeof(saved_pass_), pass.c_str());
        saved_ = true;
    }

    void WifiManager::save() noexcept
    {
        Preferences prefs;
        if (!prefs.begin("petnet", false))
            return;
        prefs.putString("ssid", saved_ssid_);
        prefs.putString("pass", saved_pass_);
        prefs.end();
    }

    void WifiManager::start(const char *ssid, const char *password) noexcept
    {
        WiFi.disconnect(false, false);
        WiFi.begin(ssid, password);
        copy_text(current_ssid_, sizeof(current_ssid_), ssid);
        link_ = Link::connecting;
        connect_ms_ = millis();
        retry_scheduled_ = false;
    }

    void WifiManager::collect(std::uint16_t found) noexcept
    {
        count_ = 0;

        for (std::uint16_t i = 0; i < found && count_ < kMaxNetworks; ++i)
        {
            const String name = WiFi.SSID(i);
            if (name.length() == 0)
                continue;

            const std::int16_t rssi = static_cast<std::int16_t>(WiFi.RSSI(i));
            bool duplicate = false;
            for (std::uint8_t j = 0; j < count_; ++j)
            {
                if (std::strcmp(aps_[j].ssid, name.c_str()) != 0)
                    continue;
                duplicate = true;
                if (rssi > aps_[j].rssi)
                    aps_[j].rssi = rssi;
                break;
            }
            if (duplicate)
                continue;

            AccessPoint &ap = aps_[count_];
            copy_text(ap.ssid, sizeof(ap.ssid), name.c_str());
            ap.rssi = rssi;
            ap.secured = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
            ++count_;
        }

        for (std::uint8_t i = 1; i < count_; ++i)
        {
            AccessPoint key = aps_[i];
            std::int8_t j = static_cast<std::int8_t>(i) - 1;
            while (j >= 0 && aps_[j].rssi < key.rssi)
            {
                aps_[j + 1] = aps_[j];
                --j;
            }
            aps_[j + 1] = key;
        }
    }

    void WifiManager::update_ip() noexcept
    {
        const String text = WiFi.localIP().toString();
        copy_text(ip_, sizeof(ip_), text.c_str());
    }

    void WifiManager::schedule_retry(std::uint32_t now_ms) noexcept
    {
        if (!auto_connect_ || !saved_)
        {
            retry_scheduled_ = false;
            return;
        }
        retry_at_ms_ = now_ms + retry_delay_ms_;
        retry_scheduled_ = true;
        if (retry_delay_ms_ < kRetryMaxMs)
        {
            retry_delay_ms_ *= 2;
            if (retry_delay_ms_ > kRetryMaxMs)
                retry_delay_ms_ = kRetryMaxMs;
        }
    }
}

#else

namespace net
{
    void WifiManager::begin() noexcept {}
    void WifiManager::update(std::uint32_t) noexcept {}
    void WifiManager::request_scan() noexcept {}
    Connect WifiManager::connect(std::uint8_t) noexcept { return Connect::failed; }
    void WifiManager::connect_saved() noexcept {}
    void WifiManager::disconnect() noexcept {}
    bool WifiManager::set_credentials(const char *, const char *) noexcept { return false; }
    void WifiManager::load() noexcept {}
    void WifiManager::save() noexcept {}
    void WifiManager::start(const char *, const char *) noexcept {}
    void WifiManager::collect(std::uint16_t) noexcept {}
    void WifiManager::update_ip() noexcept {}
    void WifiManager::schedule_retry(std::uint32_t) noexcept {}
}

#endif
