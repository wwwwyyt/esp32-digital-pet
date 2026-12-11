#pragma once

#include <cstdint>

#include "entity/entity.h"

namespace entity
{
    class Stage
    {
    public:
        static constexpr int kMaxWidth = 160;
        static constexpr int kMaxHeight = 160;
        static constexpr std::uint32_t kMaxStepMs = 100;
        void begin(int width, int height) noexcept;
        void activate(Entity *e) noexcept { current_ = e; }
        [[nodiscard]] Entity *active() const noexcept { return current_; }
        void update(std::uint32_t now_ms) noexcept;
        void draw() noexcept;
        [[nodiscard]] const std::uint16_t *frame() const noexcept { return frame_; }
        [[nodiscard]] std::uint16_t *mutable_frame() noexcept { return frame_; }
        [[nodiscard]] const std::uint16_t *band(int y) const noexcept { return frame_ + y * width_; }
        [[nodiscard]] int width() const noexcept { return width_; }
        [[nodiscard]] int height() const noexcept { return height_; }
        [[nodiscard]] std::uint32_t last_step_ms() const noexcept { return last_step_ms_; }

    private:
        std::uint16_t frame_[kMaxWidth * kMaxHeight]{};
        Entity *current_ = nullptr;
        int width_ = 0;
        int height_ = 0;
        std::uint32_t last_ms_ = 0;
        std::uint32_t last_step_ms_ = 0;
        bool started_ = false;
    };
}
