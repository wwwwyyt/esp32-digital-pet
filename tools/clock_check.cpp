#include <cstdio>
#include <cstring>

#include "clock/clock.h"
#include "clock/date_time.h"

namespace
{
    int fails = 0;

    void expect(bool condition, const char *message)
    {
        if (!condition)
        {
            ++fails;
            std::printf("FAIL: %s\n", message);
        }
    }

    void expect_text(const char *actual, const char *wanted, const char *message)
    {
        if (std::strcmp(actual, wanted) != 0)
        {
            ++fails;
            std::printf("FAIL: %s (got '%s', wanted '%s')\n", message, actual, wanted);
        }
    }
}

int main()
{
    const timekeeper::DateTime epoch = timekeeper::from_epoch(0, 0);
    expect(epoch.valid, "epoch 0 should be valid");
    expect(epoch.year == 1970 && epoch.month == 1 && epoch.day == 1, "epoch 0 date");
    expect(epoch.hour == 0 && epoch.minute == 0 && epoch.second == 0, "epoch 0 time");
    expect(epoch.weekday == 4, "1970-01-01 was Thursday");

    const timekeeper::DateTime date = timekeeper::from_epoch(1797379200, 0);
    expect(date.year == 2026 && date.month == 12 && date.day == 16, "2026-12-16 date");
    expect(date.weekday == 3, "2026-12-16 was Wednesday");

    const timekeeper::DateTime shifted = timekeeper::from_epoch(1797352200, 480);
    expect(shifted.year == 2026 && shifted.month == 12 && shifted.day == 16, "UTC+8 date rollover");
    expect(shifted.hour == 0 && shifted.minute == 30, "UTC+8 time");
    expect(shifted.weekday == 3, "UTC+8 weekday");

    const timekeeper::DateTime west = timekeeper::from_epoch(1797352200, -480);
    expect(west.year == 2026 && west.month == 12 && west.day == 15, "UTC-8 previous date");
    expect(west.hour == 8 && west.minute == 30, "UTC-8 time");
    expect(west.weekday == 2, "UTC-8 weekday");

    const timekeeper::DateTime leap = timekeeper::from_epoch(1709164800, 0);
    expect(leap.year == 2024 && leap.month == 2 && leap.day == 29, "leap day");
    expect(leap.weekday == 4, "leap day weekday");

    const timekeeper::DateTime march = timekeeper::from_epoch(1709251200, 0);
    expect(march.year == 2024 && march.month == 3 && march.day == 1, "day after leap day");
    expect(march.weekday == 5, "day after leap day weekday");

    char text[32]{};
    timekeeper::format_time(date, text, sizeof(text));
    expect_text(text, "00:00", "format time");
    timekeeper::format_date(date, text, sizeof(text));
    expect_text(text, "2026-12-16", "format date");
    expect_text(timekeeper::weekday_name(date), "周三", "weekday name");

    expect(timekeeper::to_epoch(date, 0) == 1797379200, "to_epoch UTC date");
    expect(timekeeper::to_epoch(shifted, 480) == 1797352200, "to_epoch UTC+8");
    expect(timekeeper::to_epoch(leap, 0) == 1709164800, "to_epoch leap day");

    timekeeper::DateTime bad = date;
    bad.day = 30;
    bad.month = 2;
    bad.year = 2026;
    expect(timekeeper::to_epoch(bad, 0) == 0, "to_epoch rejects invalid date");

    const timekeeper::DateTime invalid{};
    timekeeper::format_time(invalid, text, sizeof(text));
    expect_text(text, "--:--", "invalid time format");
    timekeeper::format_date(invalid, text, sizeof(text));
    expect_text(text, "----------", "invalid date format");
    expect_text(timekeeper::weekday_name(invalid), "--", "invalid weekday");

    timekeeper::Clock clock;
    clock.begin();
    expect(clock.auto_sync(), "auto sync defaults on");
    expect(clock.timezone_offset() == 480, "timezone defaults to UTC+8");
    clock.set_timezone_offset(900);
    expect(clock.timezone_offset() == 840, "timezone upper clamp");
    clock.set_timezone_offset(-900);
    expect(clock.timezone_offset() == -720, "timezone lower clamp");
    expect_text(clock.timezone_label(), "UTC-12", "timezone label lower");

    clock.set_timezone_offset(330);
    expect_text(clock.timezone_label(), "UTC+5:30", "half-hour timezone label");
    clock.cycle_timezone();
    expect(clock.timezone_offset() == 390, "cycle timezone forward");

    clock.set_timezone_offset(840);
    clock.cycle_timezone();
    expect(clock.timezone_offset() == -720, "cycle timezone wraps");
    expect_text(clock.timezone_label(), "UTC-12", "wrapped timezone label");

    clock.set_auto_sync(false);
    expect(!clock.auto_sync(), "auto sync can be disabled");

    std::printf("%s\n", fails == 0 ? "时钟模块检查全部通过" : "时钟模块检查存在失败");
    return fails == 0 ? 0 : 1;
}
