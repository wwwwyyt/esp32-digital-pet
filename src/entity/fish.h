#pragma once

#include <cstdint>

#include "entity/action.h"
#include "entity/entity.h"
#include "entity/rule.h"
#include "entity/motion.h"
#include "gfx/ease.h"

namespace entity
{
    enum class FishState : std::uint8_t
    {
        idle,
    };

    class Fish final : public Entity
    {
    public:
        void set_image(const gfx::MonoImage &img) noexcept { image_ = &img; }
        void set_color(std::uint16_t fg) noexcept { fg_ = fg; }
        void set_background(std::uint16_t bg) noexcept { bg_ = bg; }
        void set_rgb(std::uint8_t r, std::uint8_t g, std::uint8_t b) noexcept;
        void set_bounds(int width, int height) noexcept;
        void set_center(int x, int y) noexcept;
        void set_scale(float s) noexcept;
        void set_depth_range(float min_scale, float period_s, float phase_s = 0.0f) noexcept;
        void set_curve_depth(gfx::ease::Curve c) noexcept { curve_depth_ = c; }
        void set_yaw_range(float swing_deg, float period_s) noexcept;
        void set_curve_yaw(gfx::ease::Curve c) noexcept { curve_yaw_ = c; }
        void set_idle_speed(float min_px_s, float max_px_s) noexcept;
        void set_idle_leg_ms(std::uint32_t min_ms, std::uint32_t max_ms) noexcept;
        void set_move(float dx, float dy, float period_s) noexcept;
        void set_edge(Edge e) noexcept { edge_ = e; }
        void set_curve_move(gfx::ease::Curve c) noexcept { curve_move_ = c; }
        void set_ease_ramp(float ramp) noexcept;
        bool post(EventKind kind, std::int16_t arg = 0) noexcept
        {
            Event e{};
            e.kind = kind;
            e.arg = arg;
            return events_.push(e);
        }
        void set_timer(std::uint8_t id, std::uint32_t period_ms, bool repeating) noexcept;
        void restart_timer(std::uint8_t id) noexcept;
        void stop_timer(std::uint8_t id) noexcept;
        [[nodiscard]] FishState state() const noexcept { return state_; }
        [[nodiscard]] ActionPlayer &actions() noexcept { return actions_; }
        [[nodiscard]] const ActionPlayer &actions() const noexcept { return actions_; }
        [[nodiscard]] std::uint32_t state_elapsed_ms() const noexcept { return state_ms_; }
        void update(std::uint32_t dt_ms) noexcept override;
        [[nodiscard]] const gfx::Pose &pose() const noexcept override { return pose_; }
        [[nodiscard]] const gfx::MonoImage *image() const noexcept override { return image_; }
        [[nodiscard]] std::uint16_t color() const noexcept override { return fg_; }
        [[nodiscard]] std::uint16_t background() const noexcept override { return bg_; }
        [[nodiscard]] bool visible() const noexcept override { return image_ != nullptr; }
        [[nodiscard]] std::uint32_t elapsed_ms() const noexcept { return clock_ms_; }

    private:
        void recompute_pose() noexcept;
        [[nodiscard]] float move_factor(float elapsed_s) const noexcept;
        void advance_timers(std::uint32_t dt_ms) noexcept;
        void dispatch_events() noexcept;
        void update_idle() noexcept;
        void start_idle_leg() noexcept;
        [[nodiscard]] float osc_yaw_deg() const noexcept;
        [[nodiscard]] float osc_scale() const noexcept;
        void resume_idle_from_pose() noexcept;
        const gfx::MonoImage *image_ = nullptr;
        std::uint16_t fg_ = 0xFFFF;
        std::uint16_t bg_ = 0x0000;
        gfx::Pose pose_{};
        std::uint32_t clock_ms_ = 0;
        FishState state_ = FishState::idle;
        std::uint32_t state_ms_ = 0;
        EventQueue events_{};
        static constexpr std::uint8_t kTimerCount = 4;

        struct Timer
        {
            std::uint32_t period_ms = 0;
            std::uint32_t elapsed_ms = 0;
            bool repeating = false;
            bool active = false;
        };
        Timer timers_[kTimerCount]{};
        int canvas_w_ = 160;
        int canvas_h_ = 128;
        float base_x_ = 0.0f;
        float base_y_ = 0.0f;
        float move_dx_ = 0.0f;
        float move_dy_ = 0.0f;
        float move_period_s_ = 0.0f;
        std::uint32_t move_start_ms_ = 0;
        Edge edge_ = Edge::clamp;
        gfx::ease::Curve curve_move_ = gfx::ease::Curve::trapezoid;
        bool idle_enabled_ = true;
        bool leg_active_ = false;
        float speed_min_ = 18.0f;
        float speed_max_ = 34.0f;
        std::uint32_t leg_min_ms_ = 1200;
        std::uint32_t leg_max_ms_ = 2600;
        bool scale_fixed_ = false;
        float fixed_scale_ = 1.0f;
        float min_scale_ = 1.0f;
        float depth_period_s_ = 1.0f;
        float depth_phase_s_ = 0.0f;
        gfx::ease::Curve curve_depth_ = gfx::ease::Curve::sine_in_out;
        float yaw_amp_deg_ = 0.0f;
        float yaw_period_s_ = 1.0f;
        gfx::ease::Curve curve_yaw_ = gfx::ease::Curve::sine_in_out;
        float ease_ramp_ = gfx::ease::kDefaultRamp;
        ActionPlayer actions_{};
        bool actions_were_busy_ = false;
        float yaw_offset_deg_ = 0.0f;
        float scale_offset_ = 0.0f;
    };
}
