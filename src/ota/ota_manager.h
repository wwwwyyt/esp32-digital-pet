#pragma once

#include <atomic>
#include <cstdint>

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <mbedtls/sha256.h>

namespace ota
{
    class Manager
    {
    public:
        void begin() noexcept;
        void check() noexcept;
        void start() noexcept;
        void update(std::uint32_t now_ms) noexcept;

        [[nodiscard]] bool busy() const noexcept
        {
            return state_ == State::checking || state_ == State::downloading;
        }
        [[nodiscard]] bool checking() const noexcept { return state_ == State::checking; }
        [[nodiscard]] const char *status() const noexcept { return status_; }

    private:
        enum class State : std::uint8_t
        {
            idle,
            checking,
            available,
            downloading,
            failed,
            up_to_date,
        };

        State state_ = State::idle;
        bool has_update_ = false;
        bool http_started_ = false;
        bool chunked_ = false;
        enum class ChunkPhase : std::uint8_t
        {
            size,
            data,
            crlf,
        };
        ChunkPhase chunk_phase_ = ChunkPhase::size;
        std::uint32_t chunk_remaining_ = 0;
        std::uint8_t chunk_crlf_remaining_ = 0;
        String chunk_line_;
        std::atomic<bool> check_done_{false};
        bool check_ok_ = false;
        String check_manifest_;
        String check_signature_;
        std::uint32_t checking_started_ms_ = 0;
        char status_[64]{};
        char version_[24]{};
        char url_[256]{};
        char sha256_[65]{};
        std::uint32_t size_ = 0;
        std::uint32_t received_ = 0;
        std::uint32_t last_data_ms_ = 0;
        WiFiClientSecure client_;
        HTTPClient http_;
        mbedtls_sha256_context hash_{};
        bool hash_started_ = false;

        void reset_http() noexcept;
        void fail(const char *message) noexcept;
        void set_status(const char *message) noexcept;
        bool wifi_online() const noexcept;
        static void check_entry(void *arg);
        bool process_manifest(const String &payload, const String &signature) noexcept;
        bool fetch_text(const char *url, String &out) noexcept;
        bool verify_signature(const String &payload, const String &signature) noexcept;
        bool start_download() noexcept;
        bool finish_download() noexcept;
        bool download_chunk(std::uint32_t now_ms) noexcept;
        bool download_chunked(std::uint32_t now_ms) noexcept;
    };
}
