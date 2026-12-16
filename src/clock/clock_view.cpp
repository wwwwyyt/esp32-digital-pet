#include "clock/clock_view.h"

#include "gfx/fonts/font16.h"
#include "gfx/fonts/font32.h"
#include "gfx/text.h"

namespace timekeeper
{
    void draw_clock(std::uint16_t *frame, int width, int height,
                    const DateTime &now) noexcept
    {
        if (frame == nullptr || width <= 0 || height <= 0)
            return;

        char time[8]{};
        char date[16]{};
        format_time(now, time, sizeof(time));
        format_date(now, date, sizeof(date));

        const int center = width / 2;

        gfx::TextParams params{};
        params.align = gfx::Align::center;
        params.scale = 1;
        params.color = 0xFFFF;
        gfx::draw_text(frame, width, height, gfx::fonts::kFont32,
                       time, center, 2, params);

        params.scale = 1;
        params.color = 0xC618;
        gfx::draw_text(frame, width, height, gfx::fonts::kFont16,
                       date, center, 36, params);
        gfx::draw_text(frame, width, height, gfx::fonts::kFont16,
                       weekday_name(now), center, 52, params);
    }
}
