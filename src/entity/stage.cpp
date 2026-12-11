#include "entity/stage.h"

#include <algorithm>

namespace entity
{
    void Stage::begin(int width, int height) noexcept
    {
        width_ = std::clamp(width, 0, kMaxWidth);
        height_ = std::clamp(height, 0, kMaxHeight);
        started_ = false;
        last_ms_ = 0;
        last_step_ms_ = 0;
        std::fill_n(frame_, static_cast<std::size_t>(kMaxWidth) * kMaxHeight, std::uint16_t{0});
    }

    void Stage::update(std::uint32_t now_ms) noexcept
    {
        if (!started_)
        {
            started_ = true;
            last_ms_ = now_ms;
            last_step_ms_ = 0;
            if (current_ != nullptr)
                current_->update(0);
            return;
        }

        std::uint32_t dt = now_ms - last_ms_;
        last_ms_ = now_ms;

        if (dt > kMaxStepMs)
            dt = kMaxStepMs;
        last_step_ms_ = dt;
        if (current_ != nullptr)
            current_->update(dt);
    }

    void Stage::draw() noexcept
    {
        if (width_ <= 0 || height_ <= 0)
            return;
        std::uint16_t bg = 0x0000;
        if (current_ != nullptr)
            bg = current_->background();
        std::fill_n(frame_, static_cast<std::size_t>(width_) * height_, bg);

        if (current_ == nullptr || !current_->visible())
            return;
        const gfx::MonoImage *img = current_->image();
        if (img == nullptr || img->bits == nullptr)
            return;
        gfx::draw(frame_, width_, height_, *img, current_->pose(), current_->color());
    }
}
