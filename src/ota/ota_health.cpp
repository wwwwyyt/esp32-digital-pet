#include "ota/ota_health.h"

#include <Arduino.h>
#include <esp_ota_ops.h>

namespace ota
{
    namespace
    {
        constexpr std::uint32_t kHealthMs = 20000;
    }

    void Health::begin() noexcept
    {
        const esp_partition_t *running = esp_ota_get_running_partition();
        esp_ota_img_states_t state = ESP_OTA_IMG_UNDEFINED;
        if (running == nullptr ||
            esp_ota_get_state_partition(running, &state) != ESP_OK ||
            state != ESP_OTA_IMG_PENDING_VERIFY)
            return;

        pending_ = true;
        started_ms_ = millis();
        enableLoopWDT();
        Serial.println("OTA health pending");
    }

    void Health::update(std::uint32_t now_ms) noexcept
    {
        if (!pending_)
            return;
        if (now_ms - started_ms_ < kHealthMs)
            return;

        const esp_partition_t *running = esp_ota_get_running_partition();
        esp_ota_img_states_t state = ESP_OTA_IMG_UNDEFINED;
        if (running == nullptr ||
            esp_ota_get_state_partition(running, &state) != ESP_OK ||
            state != ESP_OTA_IMG_PENDING_VERIFY)
        {
            pending_ = false;
            disableLoopWDT();
            return;
        }

        if (esp_ota_mark_app_valid_cancel_rollback() != ESP_OK)
        {
            Serial.println("OTA health failed");
            esp_ota_mark_app_invalid_rollback_and_reboot();
            return;
        }

        pending_ = false;
        disableLoopWDT();
        Serial.println("OTA health confirmed");
    }
}
