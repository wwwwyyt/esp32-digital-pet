#include "ota/ota_manager.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <ArduinoJson.h>
#include <Update.h>
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <mbedtls/base64.h>
#include <mbedtls/md.h>
#include <mbedtls/pk.h>

#include "ota/ota_config.h"
#include "ota/ota_public_key.h"

namespace ota
{
    namespace
    {
        bool parse_version(const char *text, std::uint16_t out[3]) noexcept
        {
            if (text == nullptr)
                return false;
            if (*text == 'v' || *text == 'V')
                ++text;

            for (int i = 0; i < 3; ++i)
            {
                if (*text < '0' || *text > '9')
                    return false;
                std::uint32_t value = 0;
                while (*text >= '0' && *text <= '9')
                {
                    value = value * 10u + static_cast<std::uint32_t>(*text - '0');
                    if (value > 0xFFFFu)
                        return false;
                    ++text;
                }
                out[i] = static_cast<std::uint16_t>(value);
                if (i < 2)
                {
                    if (*text != '.')
                        return false;
                    ++text;
                }
            }
            return *text == '\0';
        }

        int compare_versions(const char *left, const char *right) noexcept
        {
            std::uint16_t a[3]{};
            std::uint16_t b[3]{};
            if (!parse_version(left, a) || !parse_version(right, b))
                return 0;
            for (int i = 0; i < 3; ++i)
            {
                if (a[i] < b[i])
                    return -1;
                if (a[i] > b[i])
                    return 1;
            }
            return 0;
        }
    }

    void Manager::begin() noexcept
    {
        std::snprintf(status_, sizeof(status_), "当前 %s", kFirmwareVersion);
    }

    void Manager::set_status(const char *message) noexcept
    {
        if (message == nullptr)
            message = "";
        std::strncpy(status_, message, sizeof(status_) - 1);
        status_[sizeof(status_) - 1] = '\0';
    }

    void Manager::reset_http() noexcept
    {
        if (http_started_)
        {
            http_.end();
            http_started_ = false;
        }
        client_.stop();
        if (hash_started_)
        {
            mbedtls_sha256_free(&hash_);
            hash_started_ = false;
        }
    }

    void Manager::fail(const char *message) noexcept
    {
        Update.abort();
        reset_http();
        state_ = State::failed;
        has_update_ = false;
        set_status(message);
    }

    bool Manager::wifi_online() const noexcept
    {
        return WiFi.status() == WL_CONNECTED;
    }

    bool Manager::fetch_text(const char *url, String &out) noexcept
    {
        reset_http();
        client_.setInsecure();
        http_.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
        http_.setTimeout(30000);
        if (!http_.begin(client_, url))
        {
            Serial.printf("OTA fetch begin failed: %s\n", url);
            return false;
        }
        http_started_ = true;

        const int code = http_.GET();
        if (code != HTTP_CODE_OK)
        {
            Serial.printf("OTA fetch failed: %s code=%d err=%s\n", url, code,
                          http_.errorToString(code).c_str());
            reset_http();
            return false;
        }

        out = http_.getString();
        reset_http();
        Serial.printf("OTA fetch ok: %s bytes=%u\n", url,
                      static_cast<unsigned>(out.length()));
        return out.length() > 0;
    }

    bool Manager::verify_signature(const String &payload, const String &signature) noexcept
    {
        String encoded = signature;
        encoded.trim();
        if (encoded.length() == 0)
            return false;

        std::uint8_t raw[128]{};
        std::size_t raw_length = 0;
        if (mbedtls_base64_decode(raw, sizeof(raw), &raw_length,
                                  reinterpret_cast<const unsigned char *>(encoded.c_str()),
                                  encoded.length()) != 0 ||
            raw_length == 0)
            return false;

        std::uint8_t digest[32]{};
        if (mbedtls_sha256_ret(reinterpret_cast<const unsigned char *>(payload.c_str()),
                               payload.length(), digest, 0) != 0)
            return false;

        mbedtls_pk_context key;
        mbedtls_pk_init(&key);
        const int parse = mbedtls_pk_parse_public_key(
            &key, reinterpret_cast<const unsigned char *>(kPublicKeyPem),
            std::strlen(kPublicKeyPem) + 1);
        if (parse != 0)
        {
            mbedtls_pk_free(&key);
            return false;
        }

        const int verify = mbedtls_pk_verify(&key, MBEDTLS_MD_SHA256, digest,
                                             sizeof(digest), raw, raw_length);
        mbedtls_pk_free(&key);
        return verify == 0;
    }

    bool Manager::process_manifest(const String &payload, const String &signature) noexcept
    {
        if (!verify_signature(payload, signature))
        {
            Serial.println("OTA signature invalid");
            fail("签名无效");
            return false;
        }

        JsonDocument doc;
        const DeserializationError error = deserializeJson(doc, payload);
        if (error)
        {
            Serial.printf("OTA manifest parse failed: %s\n", error.c_str());
            fail("清单无效");
            return false;
        }

        if (!doc["version"].is<const char *>() || !doc["url"].is<const char *>() ||
            !doc["size"].is<std::uint32_t>() || !doc["sha256"].is<const char *>())
        {
            Serial.println("OTA manifest fields invalid");
            fail("清单无效");
            return false;
        }

        const char *version = doc["version"].as<const char *>();
        const char *url = doc["url"].as<const char *>();
        const char *sha = doc["sha256"].as<const char *>();
        const std::uint32_t size = doc["size"].as<std::uint32_t>();
        std::uint16_t parsed[3]{};

        if (version == nullptr || url == nullptr || sha == nullptr ||
            !parse_version(version, parsed) || !parse_version(kFirmwareVersion, parsed) ||
            size == 0 || size > 0x400000u ||
            std::strncmp(url, "https://", 8) != 0 ||
            std::strlen(url) >= sizeof(url_) ||
            std::strlen(sha) != 64)
        {
            Serial.println("OTA manifest values invalid");
            fail("清单无效");
            return false;
        }

        for (const char *p = sha; *p != '\0'; ++p)
        {
            const bool hex = (*p >= '0' && *p <= '9') ||
                             (*p >= 'a' && *p <= 'f') ||
                             (*p >= 'A' && *p <= 'F');
            if (!hex)
            {
                Serial.println("OTA manifest sha256 invalid");
                fail("清单无效");
                return false;
            }
        }

        if (compare_versions(kFirmwareVersion, version) >= 0)
        {
            state_ = State::up_to_date;
            has_update_ = false;
            set_status("已是最新");
            return true;
        }

        std::strncpy(version_, version, sizeof(version_) - 1);
        version_[sizeof(version_) - 1] = '\0';
        std::strncpy(url_, url, sizeof(url_) - 1);
        url_[sizeof(url_) - 1] = '\0';
        std::strncpy(sha256_, sha, sizeof(sha256_) - 1);
        sha256_[sizeof(sha256_) - 1] = '\0';
        size_ = size;
        state_ = State::available;
        has_update_ = true;

        char message[64]{};
        std::snprintf(message, sizeof(message), "发现新版本 %s", version_);
        set_status(message);
        return true;
    }

    void Manager::check_entry(void *arg)
    {
        Manager *self = static_cast<Manager *>(arg);
        self->check_manifest_.clear();
        self->check_signature_.clear();
        const bool ok = self->fetch_text(kManifestUrl, self->check_manifest_) &&
                        self->fetch_text(kSignatureUrl, self->check_signature_);
        self->check_ok_ = ok;
        self->check_done_.store(true);
        vTaskDelete(nullptr);
    }

    void Manager::check() noexcept
    {
        if (state_ == State::downloading || state_ == State::checking)
            return;
        has_update_ = false;
        if (!wifi_online())
        {
            fail("等待 WiFi");
            return;
        }

        check_done_.store(false);
        check_ok_ = false;
        check_manifest_.clear();
        check_signature_.clear();
        checking_started_ms_ = millis();
        state_ = State::checking;
        set_status("检查中");
        if (xTaskCreate(check_entry, "ota-check", 12288, this, 1, nullptr) != pdPASS)
        {
            fail("检查失败");
        }
    }

    bool Manager::start_download() noexcept
    {
        reset_http();
        client_.setInsecure();
        http_.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
        http_.setTimeout(15000);
        if (!http_.begin(client_, url_))
        {
            fail("下载失败");
            return false;
        }
        http_started_ = true;

        const int code = http_.GET();
        if (code != HTTP_CODE_OK)
        {
            fail("下载失败");
            return false;
        }

        const int total = http_.getSize();
        if (total > 0 && static_cast<std::uint32_t>(total) != size_)
        {
            fail("下载失败");
            return false;
        }

        chunked_ = total < 0;
        chunk_phase_ = ChunkPhase::size;
        chunk_remaining_ = 0;
        chunk_crlf_remaining_ = 0;
        chunk_line_.clear();
        Serial.print("OTA download size=");
        Serial.print(size_);
        Serial.print(" chunked=");
        Serial.println(chunked_ ? 1 : 0);
        Serial.print("OTA free=");
        Serial.print(ESP.getFreeHeap());
        Serial.print(" flash=");
        Serial.println(ESP.getFlashChipSize());

        if (!Update.begin(size_))
        {
            Serial.print("OTA begin failed: ");
            Serial.print(Update.getError());
            Serial.print(' ');
            Serial.println(Update.errorString());
            fail("写入失败");
            return false;
        }

        mbedtls_sha256_init(&hash_);
        if (mbedtls_sha256_starts_ret(&hash_, 0) != 0)
        {
            fail("校验失败");
            return false;
        }
        hash_started_ = true;

        received_ = 0;
        last_data_ms_ = millis();
        state_ = State::downloading;
        set_status("下载 0%");
        return true;
    }

    void Manager::start() noexcept
    {
        if (state_ == State::downloading)
            return;
        if (!has_update_ || state_ != State::available)
        {
            set_status("无可用更新");
            return;
        }
        if (!wifi_online())
        {
            fail("等待 WiFi");
            return;
        }
        start_download();
    }

    bool Manager::finish_download() noexcept
    {
        unsigned char digest[32]{};
        if (mbedtls_sha256_finish_ret(&hash_, digest) != 0)
        {
            fail("校验失败");
            return false;
        }
        mbedtls_sha256_free(&hash_);
        hash_started_ = false;

        char hex[65]{};
        for (int i = 0; i < 32; ++i)
            std::snprintf(hex + i * 2, 3, "%02x", static_cast<unsigned>(digest[i]));

        if (std::strcmp(hex, sha256_) != 0)
        {
            fail("校验失败");
            return false;
        }

        if (!Update.end(true))
        {
            Serial.print("OTA end failed: ");
            Serial.print(Update.getError());
            Serial.print(' ');
            Serial.println(Update.errorString());
            fail("写入失败");
            return false;
        }

        reset_http();
        state_ = State::idle;
        has_update_ = false;
        set_status("更新成功");
        delay(500);
        ESP.restart();
        return true;
    }

    bool Manager::download_chunk(std::uint32_t now_ms) noexcept
    {
        if (chunked_)
            return download_chunked(now_ms);

        WiFiClient *stream = http_.getStreamPtr();
        if (stream == nullptr)
        {
            fail("下载失败");
            return false;
        }

        const int available = stream->available();
        if (available > 0)
        {
            std::uint8_t buffer[1024];
            const int chunk = std::min(available, static_cast<int>(sizeof(buffer)));
            const int read = static_cast<int>(stream->readBytes(
                reinterpret_cast<char *>(buffer), static_cast<std::size_t>(chunk)));
            if (read <= 0)
            {
                fail("下载失败");
                return false;
            }
            if (received_ + static_cast<std::uint32_t>(read) > size_)
            {
                fail("下载失败");
                return false;
            }
            if (Update.write(buffer, static_cast<std::size_t>(read)) != static_cast<std::size_t>(read))
            {
                Serial.print("OTA write failed at ");
                Serial.print(received_);
                Serial.print(": ");
                Serial.print(Update.getError());
                Serial.print(' ');
                Serial.println(Update.errorString());
                fail("写入失败");
                return false;
            }
            if (mbedtls_sha256_update_ret(&hash_, buffer, static_cast<std::size_t>(read)) != 0)
            {
                fail("校验失败");
                return false;
            }
            received_ += static_cast<std::uint32_t>(read);
            last_data_ms_ = now_ms;

            if (received_ == size_)
                return finish_download();

            char message[32]{};
            const std::uint32_t percent = received_ * 100u / size_;
            std::snprintf(message, sizeof(message), "下载 %u%%", static_cast<unsigned>(percent));
            set_status(message);
            return true;
        }

        if (now_ms - last_data_ms_ > 20000u)
        {
            fail("下载失败");
            return false;
        }
        return true;
    }

    bool Manager::download_chunked(std::uint32_t now_ms) noexcept
    {
        WiFiClient *stream = http_.getStreamPtr();
        if (stream == nullptr)
        {
            fail("下载失败");
            return false;
        }

        if (chunk_phase_ == ChunkPhase::size)
        {
            while (stream->available() > 0)
            {
                const int c = stream->read();
                if (c < 0)
                    break;
                last_data_ms_ = now_ms;
                if (c == '\n')
                {
                    chunk_line_.trim();
                    const char *line = chunk_line_.c_str();
                    char *end = nullptr;
                    const unsigned long n = std::strtoul(line, &end, 16);
                    if (end == line)
                    {
                        fail("下载失败");
                        return false;
                    }
                    while (*end == ' ' || *end == '\t')
                        ++end;
                    if (*end == ';')
                        while (*end != '\0')
                            ++end;
                    if (*end != '\0')
                    {
                        fail("下载失败");
                        return false;
                    }
                    chunk_line_.clear();
                    if (n == 0)
                    {
                        if (received_ == size_)
                            return finish_download();
                        fail("下载失败");
                        return false;
                    }
                    if (n > static_cast<unsigned long>(size_ - received_))
                    {
                        fail("下载失败");
                        return false;
                    }
                    chunk_remaining_ = static_cast<std::uint32_t>(n);
                    chunk_phase_ = ChunkPhase::data;
                    return true;
                }
                if (chunk_line_.length() >= 16)
                {
                    fail("下载失败");
                    return false;
                }
                chunk_line_ += static_cast<char>(c);
            }
        }
        else if (chunk_phase_ == ChunkPhase::data)
        {
            if (chunk_remaining_ == 0)
            {
                chunk_phase_ = ChunkPhase::crlf;
                chunk_crlf_remaining_ = 2;
                return true;
            }

            const int available = stream->available();
            if (available > 0)
            {
                std::uint8_t buffer[1024];
                const std::uint32_t limit =
                    std::min<std::uint32_t>(chunk_remaining_, static_cast<std::uint32_t>(available));
                const int read = static_cast<int>(stream->readBytes(
                    reinterpret_cast<char *>(buffer),
                    static_cast<std::size_t>(std::min<std::uint32_t>(limit, sizeof(buffer)))));
                if (read <= 0)
                {
                    fail("下载失败");
                    return false;
                }
                if (received_ + static_cast<std::uint32_t>(read) > size_)
                {
                    fail("下载失败");
                    return false;
                }
                if (Update.write(buffer, static_cast<std::size_t>(read)) != static_cast<std::size_t>(read))
                {
                    Serial.print("OTA write failed at ");
                    Serial.print(received_);
                    Serial.print(": ");
                    Serial.print(Update.getError());
                    Serial.print(' ');
                    Serial.println(Update.errorString());
                    fail("写入失败");
                    return false;
                }
                if (mbedtls_sha256_update_ret(&hash_, buffer, static_cast<std::size_t>(read)) != 0)
                {
                    fail("校验失败");
                    return false;
                }
                received_ += static_cast<std::uint32_t>(read);
                chunk_remaining_ -= static_cast<std::uint32_t>(read);
                last_data_ms_ = now_ms;

                if (received_ == size_)
                    return finish_download();

                char message[32]{};
                const std::uint32_t percent = received_ * 100u / size_;
                std::snprintf(message, sizeof(message), "下载 %u%%", static_cast<unsigned>(percent));
                set_status(message);

                if (chunk_remaining_ == 0)
                {
                    chunk_phase_ = ChunkPhase::crlf;
                    chunk_crlf_remaining_ = 2;
                }
                return true;
            }
        }
        else
        {
            while (chunk_crlf_remaining_ > 0 && stream->available() > 0)
            {
                const int c = stream->read();
                if (c < 0)
                    break;
                if (chunk_crlf_remaining_ == 2 && c != '\r')
                {
                    fail("下载失败");
                    return false;
                }
                if (chunk_crlf_remaining_ == 1 && c != '\n')
                {
                    fail("下载失败");
                    return false;
                }
                last_data_ms_ = now_ms;
                --chunk_crlf_remaining_;
            }
            if (chunk_crlf_remaining_ == 0)
            {
                chunk_phase_ = ChunkPhase::size;
                chunk_line_.clear();
            }
        }

        if (now_ms - last_data_ms_ > 20000u)
        {
            fail("下载失败");
            return false;
        }
        return true;
    }

    void Manager::update(std::uint32_t now_ms) noexcept
    {
        if (state_ == State::checking)
        {
            if (!check_done_.load())
            {
                static const char *const dots[] = {"", ".", "..", "..."};
                const std::uint32_t index =
                    ((now_ms - checking_started_ms_) / 400u) % 4u;
                char message[24]{};
                std::snprintf(message, sizeof(message), "检查中%s", dots[index]);
                set_status(message);
                return;
            }

            const bool ok = check_ok_;
            String payload = check_manifest_;
            String signature = check_signature_;
            check_manifest_.clear();
            check_signature_.clear();
            state_ = State::idle;
            if (!ok)
            {
                fail("网络失败");
                return;
            }
            process_manifest(payload, signature);
            return;
        }

        if (state_ != State::downloading)
            return;
        download_chunk(now_ms);
    }
}
