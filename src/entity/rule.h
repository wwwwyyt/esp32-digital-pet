#pragma once

#include <cstdint>

#include "entity/action.h"

namespace entity
{
    struct Fish;

    enum class EventKind : std::uint8_t
    {
        none,
        timer,
        poke,
        action_done,
        edge_hit,
    };

    struct Event
    {
        EventKind kind = EventKind::none;
        std::int16_t arg = 0;
    };

    class EventQueue
    {
    public:
        static constexpr std::uint8_t kCapacity = 8;
        static constexpr std::uint8_t kIndexMask = kCapacity - 1;
        bool push(const Event &e) noexcept
        {
            if (count_ >= kCapacity)
                return false;
            items_[tail_] = e;
            tail_ = static_cast<std::uint8_t>((tail_ + 1) & kIndexMask);
            ++count_;
            return true;
        }
        bool pop(Event &out) noexcept
        {
            if (count_ == 0)
                return false;
            out = items_[head_];
            head_ = static_cast<std::uint8_t>((head_ + 1) & kIndexMask);
            --count_;
            return true;
        }
        [[nodiscard]] bool empty() const noexcept { return count_ == 0; }
        [[nodiscard]] std::uint8_t size() const noexcept { return count_; }

    private:
        Event items_[kCapacity]{};
        std::uint8_t head_ = 0;
        std::uint8_t tail_ = 0;
        std::uint8_t count_ = 0;
    };

    enum class TriggerPolicy : std::uint8_t
    {
        enqueue,
        enqueue_front,
        preempt,
        ignore_if_busy,
    };
    using Predicate = bool (*)(const Fish &, const Event &);
    using Effect = void (*)(Fish &, const Event &);
    inline constexpr std::int16_t kAnyArg = -1;

    struct Trigger
    {
        EventKind kind = EventKind::none;
        std::int16_t arg = kAnyArg;
        std::uint8_t priority = 0;
        Predicate when = nullptr;
        Effect effect = nullptr;
        Action action{};
        TriggerPolicy policy = TriggerPolicy::enqueue;
    };
}
