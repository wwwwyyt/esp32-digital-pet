#include "ui/ui.h"

#include <cstddef>
#include <cstdio>
#include <cstring>

#include "gfx/fonts/font16.h"
#include "gfx/text.h"

namespace ui
{
    namespace
    {
        constexpr std::uint16_t kBackground = 0x0000;
        constexpr std::uint16_t kNavBackground = 0x18E3;
        constexpr std::uint16_t kText = 0xFFFF;
        constexpr std::uint16_t kMuted = 0x8C71;
        constexpr std::uint16_t kSelected = 0x05FF;
        constexpr std::uint16_t kSelectedText = 0x0000;
        constexpr std::uint16_t kOnline = 0x07E0;
        constexpr std::uint16_t kNoticeBackground = 0x7800;
        constexpr std::uint16_t kScrollTrack = 0x4208;

        constexpr int kNavHeight = 17;
        constexpr int kRowHeight = 17;
        constexpr int kTextX = 6;
        constexpr int kBodyGap = 2;
        constexpr std::uint32_t kNoticeMs = 1800;

        inline int min_int(int a, int b) noexcept { return a < b ? a : b; }
        inline int max_int(int a, int b) noexcept { return a > b ? a : b; }

        int days_in_month(int year, int month) noexcept
        {
            static constexpr int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            if (month < 1 || month > 12)
                return 31;
            int result = days[month - 1];
            if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0))
                ++result;
            return result;
        }

        void fill_rect(std::uint16_t *frame, int width, int height,
                       int x, int y, int w, int h, std::uint16_t color) noexcept
        {
            const int x0 = max_int(0, x);
            const int y0 = max_int(0, y);
            const int x1 = min_int(width, x + w);
            const int y1 = min_int(height, y + h);
            for (int row = y0; row < y1; ++row)
            {
                std::uint16_t *pixels = frame + static_cast<std::size_t>(row) * width;
                for (int col = x0; col < x1; ++col)
                    pixels[col] = color;
            }
        }

        int text_width(const char *text) noexcept
        {
            return gfx::measure_text(gfx::fonts::kFont16, text).width;
        }

        void draw_text(std::uint16_t *frame, int width, int height,
                       int x, int y, const char *text, std::uint16_t color) noexcept
        {
            gfx::TextParams params{};
            params.color = color;
            gfx::draw_text(frame, width, height, gfx::fonts::kFont16, text, x, y, params);
        }

        void draw_right(std::uint16_t *frame, int width, int height,
                        int right, int y, const char *text, std::uint16_t color) noexcept
        {
            draw_text(frame, width, height, right - text_width(text), y, text, color);
        }

        int utf8_size(const char *text) noexcept
        {
            const unsigned char c = static_cast<unsigned char>(*text);
            if (c < 0x80)
                return 1;
            if ((c >> 5) == 0x06)
                return 2;
            if ((c >> 4) == 0x0E)
                return 3;
            return 4;
        }

        void draw_fit(std::uint16_t *frame, int width, int height,
                      int x, int y, int max_width, const char *text,
                      std::uint16_t color) noexcept
        {
            int used = 0;
            const char *end = text;
            while (*end != '\0')
            {
                int size = utf8_size(end);
                for (int i = 0; i < size; ++i)
                {
                    if (end[i] != '\0')
                        continue;
                    size = i;
                    break;
                }
                if (size == 0)
                    break;

                char glyph[5]{};
                for (int i = 0; i < size; ++i)
                    glyph[i] = end[i];
                const int advance = text_width(glyph);
                if (used + advance > max_width)
                    break;
                used += advance;
                end += size;
            }

            if (end == text)
                return;

            char buffer[40]{};
            const std::size_t length = static_cast<std::size_t>(end - text);
            const std::size_t copied = length < sizeof(buffer) - 1 ? length : sizeof(buffer) - 1;
            std::memcpy(buffer, text, copied);
            draw_text(frame, width, height, x, y, buffer, color);
        }

        void draw_center(std::uint16_t *frame, int width, int height,
                         int y, const char *text, std::uint16_t color) noexcept
        {
            draw_text(frame, width, height, (width - text_width(text)) / 2, y, text, color);
        }
    }

    void Ui::begin(Host &host) noexcept
    {
        host_ = &host;
        screen_ = Screen::hidden;
        item_ = 0;
        notice_ = Notice::none;
        notice_ms_ = 0;
        qr_cache_[0] = '\0';
        qr_.size = 0;
    }

    void Ui::handle(input::Key key) noexcept
    {
        if (host_ == nullptr || key == input::Key::none)
            return;

        if (screen_ == Screen::update && host_->ota_busy())
            return;

        if (screen_ == Screen::hidden)
        {
            if (key == input::Key::back)
            {
                open(Screen::menu);
                return;
            }

            if (key == input::Key::forward || key == input::Key::backward)
            {
                const std::uint8_t count = host_->pet_count();
                if (count > 1)
                {
                    int next = static_cast<int>(host_->current_pet());
                    next += key == input::Key::forward ? 1 : -1;
                    if (next < 0)
                        next = static_cast<int>(count) - 1;
                    else if (next >= static_cast<int>(count))
                        next = 0;
                    host_->select_pet(static_cast<std::uint8_t>(next));
                }
            }
            return;
        }

        if (screen_ == Screen::setup)
        {
            if (key == input::Key::back)
                screen_ = Screen::hidden;
            else if (key == input::Key::confirm)
                open(Screen::menu);
            return;
        }

        if (screen_ == Screen::manual)
        {
            if (key == input::Key::forward)
                adjust_manual(1);
            else if (key == input::Key::backward)
                adjust_manual(-1);
            else if (key == input::Key::back)
                open(Screen::clock);
            else if (key == input::Key::confirm)
            {
                if (item_ < 4)
                    ++item_;
                else if (host_->set_clock_manual(manual_))
                    open(Screen::clock);
            }
            return;
        }

        notice_ = Notice::none;

        switch (key)
        {
        case input::Key::forward:
            move(1);
            break;
        case input::Key::backward:
            move(-1);
            break;
        case input::Key::back:
            back();
            break;
        case input::Key::confirm:
            activate();
            break;
        default:
            break;
        }
    }

    void Ui::tick(std::uint32_t dt_ms) noexcept
    {
        clamp_item();
        if (notice_ == Notice::none)
            return;

        notice_ms_ += dt_ms;
        if (notice_ms_ >= kNoticeMs)
        {
            notice_ = Notice::none;
            notice_ms_ = 0;
        }
    }

    Snapshot Ui::snapshot() const noexcept
    {
        Snapshot out{};
        if (host_ == nullptr)
            return out;

        out.visible = screen_ != Screen::hidden;
        out.notice = notice_text();

        const std::uint8_t current = host_->current_pet();
        if (current < host_->pet_count())
            out.pet = host_->pet_name(current);

        if (screen_ == Screen::hidden)
        {
            out.screen = "pet";
            out.title = "宠物";
            return out;
        }

        out.title = title();

        if (screen_ == Screen::setup)
        {
            out.screen = "setup";
            out.status = host_->provision_state();
            return out;
        }

        switch (screen_)
        {
        case Screen::menu:
            out.screen = "menu";
            break;
        case Screen::pets:
            out.screen = "pets";
            break;
        case Screen::network:
            out.screen = "network";
            out.status = host_->wifi_status();
            break;
        case Screen::networks:
            out.screen = "networks";
            out.status = host_->wifi_status();
            break;
        case Screen::clock:
            out.screen = "clock";
            out.status = host_->clock_timezone_label();
            break;
        case Screen::manual:
            out.screen = "manual";
            out.status = host_->clock_timezone_label();
            break;
        case Screen::sleep:
            out.screen = "sleep";
            break;
        case Screen::update:
            out.screen = "update";
            out.status = host_->ota_status();
            break;
        default:
            break;
        }

        std::uint8_t count = item_count();
        if (count > Snapshot::kMaxItems)
            count = Snapshot::kMaxItems;
        out.count = count;

        for (std::uint8_t i = 0; i < count; ++i)
        {
            out.items[i] = item_label(i);
            out.secured[i] = screen_ == Screen::networks && host_->network_secured(i);
        }

        out.selected = count > 0 && item_ < count ? item_ : 0;
        return out;
    }

    void Ui::draw(std::uint16_t *frame, int width, int height) noexcept
    {
        if (frame == nullptr || width <= 0 || height <= 0 || host_ == nullptr)
            return;
        if (screen_ == Screen::hidden)
            return;

        fill_rect(frame, width, height, 0, 0, width, height, kBackground);
        fill_rect(frame, width, height, 0, 0, width, kNavHeight, kNavBackground);
        draw_text(frame, width, height, kTextX, 0, title(), kText);

        if (screen_ == Screen::setup)
        {
            draw_right(frame, width, height, width - kTextX, 0,
                       host_->provision_state(), host_->provision_connected() ? kOnline : kMuted);
            draw_setup(frame, width, height);
            return;
        }

        if (screen_ == Screen::network || screen_ == Screen::networks)
        {
            draw_right(frame, width, height, width - kTextX, 0,
                       host_->wifi_status(), host_->wifi_connected() ? kOnline : kMuted);
        }
        else if (screen_ == Screen::clock || screen_ == Screen::manual)
        {
            draw_right(frame, width, height, width - kTextX, 0,
                       host_->clock_timezone_label(), kMuted);
        }
        else if (screen_ == Screen::update)
        {
            draw_fit(frame, width, height, kTextX, kNavHeight + 4, width - kTextX * 2,
                     host_->ota_status(), kText);
        }

        int top = body_top(height);
        if (screen_ == Screen::network)
        {
            char line[48]{};
            std::snprintf(line, sizeof(line), "状态 %s", host_->wifi_status());
            draw_text(frame, width, height, kTextX, kNavHeight + 4, line, kText);

            const char *second = host_->wifi_connected() ? host_->wifi_ssid() : host_->wifi_ip();
            if (second != nullptr && second[0] != '\0')
                draw_fit(frame, width, height, kTextX, kNavHeight + 20, width - kTextX * 2,
                         second, kMuted);

            fill_rect(frame, width, height, kTextX, top - 4, width - kTextX, 1, kNavBackground);
        }

        const std::uint8_t count = item_count();
        const int rows = visible_rows(height);
        if (count == 0)
        {
            const char *message = host_->wifi_scanning() ? "扫描中" : "无网络";
            if (screen_ == Screen::networks)
                draw_center(frame, width, height, top + 8, message, kMuted);
        }
        else if (rows > 0)
        {
            const int start = item_ >= rows ? item_ - rows + 1 : 0;
            for (int row = 0; row < rows; ++row)
            {
                const std::uint8_t index = static_cast<std::uint8_t>(start + row);
                if (index >= count)
                    break;

                const int y = top + row * kRowHeight;
                const bool chosen = index == item_;
                if (chosen)
                    fill_rect(frame, width, height, 0, y, width, kRowHeight, kSelected);

                draw_fit(frame, width, height, kTextX, y, width - kTextX * 2 - 8,
                         item_label(index), chosen ? kSelectedText : kText);

                if (screen_ == Screen::networks && host_->network_secured(index))
                    draw_text(frame, width, height, width - 12, y, "*",
                              chosen ? kSelectedText : kMuted);
            }

            if (count > static_cast<std::uint8_t>(rows))
            {
                const int track = rows * kRowHeight;
                const int thumb = max_int(8, track * rows / count);
                const int travel = track - thumb;
                const int offset = count > 1 ? travel * item_ / (count - 1) : 0;
                fill_rect(frame, width, height, width - 2, top, 2, track, kScrollTrack);
                fill_rect(frame, width, height, width - 2, top + offset, 2, thumb, kSelected);
            }
        }

        if (notice_ != Notice::none)
        {
            fill_rect(frame, width, height, 0, height - kRowHeight, width, kRowHeight,
                      kNoticeBackground);
            draw_text(frame, width, height, kTextX, height - kRowHeight, notice_text(), kText);
        }
    }

    void Ui::adjust_manual(int delta) noexcept
    {
        switch (item_)
        {
        case 0:
        {
            int year = static_cast<int>(manual_.year) + delta;
            if (year < 2020)
                year = 2099;
            else if (year > 2099)
                year = 2020;
            manual_.year = static_cast<std::uint16_t>(year);
            break;
        }
        case 1:
        {
            int month = static_cast<int>(manual_.month) + delta;
            if (month < 1)
                month = 12;
            else if (month > 12)
                month = 1;
            manual_.month = static_cast<std::uint8_t>(month);
            break;
        }
        case 2:
        {
            const int limit = days_in_month(manual_.year, manual_.month);
            int day = static_cast<int>(manual_.day) + delta;
            if (day < 1)
                day = limit;
            else if (day > limit)
                day = 1;
            manual_.day = static_cast<std::uint8_t>(day);
            break;
        }
        case 3:
        {
            int hour = static_cast<int>(manual_.hour) + delta;
            if (hour < 0)
                hour = 23;
            else if (hour > 23)
                hour = 0;
            manual_.hour = static_cast<std::uint8_t>(hour);
            break;
        }
        case 4:
        {
            int minute = static_cast<int>(manual_.minute) + delta;
            if (minute < 0)
                minute = 59;
            else if (minute > 59)
                minute = 0;
            manual_.minute = static_cast<std::uint8_t>(minute);
            break;
        }
        default:
            break;
        }

        if (item_ < 3)
        {
            const int limit = days_in_month(manual_.year, manual_.month);
            if (manual_.day > limit)
                manual_.day = static_cast<std::uint8_t>(limit);
        }
        manual_.second = 0;
        manual_.valid = true;
    }

    void Ui::open(Screen screen) noexcept
    {
        screen_ = screen;
        item_ = 0;
        notice_ = Notice::none;
        notice_ms_ = 0;
        clamp_item();
    }

    void Ui::back() noexcept
    {
        switch (screen_)
        {
        case Screen::menu:
            screen_ = Screen::hidden;
            break;
        case Screen::pets:
        case Screen::network:
        case Screen::clock:
            open(Screen::menu);
            break;
        case Screen::setup:
            screen_ = Screen::hidden;
            break;
        case Screen::networks:
            open(Screen::network);
            break;
        case Screen::manual:
            open(Screen::clock);
            break;
        case Screen::sleep:
        case Screen::update:
            open(Screen::menu);
            break;
        default:
            break;
        }
    }

    void Ui::activate() noexcept
    {
        if (host_ == nullptr)
            return;

        if (screen_ == Screen::menu)
        {
            if (item_ == 0)
            {
                open(Screen::pets);
            }
            else if (item_ == 1)
            {
                open(Screen::network);
            }
            else if (item_ == 2)
            {
                open(Screen::clock);
            }
            else if (item_ == 3)
            {
                open(Screen::sleep);
                const std::uint8_t current = host_->sleep_policy();
                if (current < host_->sleep_policy_count())
                    item_ = current;
            }
            else
            {
                open(Screen::update);
            }
            return;
        }

        if (screen_ == Screen::setup)
        {
            open(Screen::menu);
            return;
        }

        if (screen_ == Screen::pets)
        {
            host_->select_pet(item_);
            screen_ = Screen::hidden;
            notice_ = Notice::none;
            return;
        }

        if (screen_ == Screen::network)
        {
            if (item_ == 0)
            {
                host_->start_provisioning();
                open(Screen::setup);
            }
            else if (item_ == 1)
            {
                host_->scan_networks();
                open(Screen::networks);
            }
            else if (item_ == 2)
            {
                host_->disconnect_network();
            }
            else
            {
                notice_ = Notice::provision;
                notice_ms_ = 0;
            }
            return;
        }

        if (screen_ == Screen::clock)
        {
            if (item_ == 0)
            {
                host_->toggle_clock_auto_sync();
            }
            else if (item_ == 1)
            {
                host_->cycle_clock_timezone();
            }
            else
            {
                manual_ = host_->clock_now();
                if (!manual_.valid)
                {
                    manual_ = timekeeper::DateTime{};
                    manual_.year = 2026;
                    manual_.month = 1;
                    manual_.day = 1;
                    manual_.hour = 12;
                    manual_.minute = 0;
                    manual_.second = 0;
                    manual_.weekday = 4;
                    manual_.valid = true;
                }
                manual_.second = 0;
                open(Screen::manual);
            }
            return;
        }

        if (screen_ == Screen::sleep)
        {
            host_->set_sleep_policy(item_);
            open(Screen::menu);
            return;
        }

        if (screen_ == Screen::update)
        {
            if (item_ == 0)
                host_->ota_check();
            else
                host_->ota_start();
            return;
        }

        if (screen_ == Screen::networks && item_count() > 0)
        {
            const Result result = host_->connect_network(item_);
            if (result == Result::need_password)
            {
                notice_ = Notice::need_password;
                notice_ms_ = 0;
            }
            else if (result == Result::failed)
            {
                notice_ = Notice::connect_failed;
                notice_ms_ = 0;
            }
            else
            {
                open(Screen::network);
            }
        }
    }

    void Ui::move(int delta) noexcept
    {
        const std::uint8_t count = item_count();
        if (count == 0)
            return;

        int next = static_cast<int>(item_) + delta;
        if (next < 0)
            next = static_cast<int>(count) - 1;
        else if (next >= static_cast<int>(count))
            next = 0;
        item_ = static_cast<std::uint8_t>(next);
    }

    void Ui::clamp_item() noexcept
    {
        const std::uint8_t count = item_count();
        if (count == 0)
        {
            item_ = 0;
            return;
        }
        if (item_ >= count)
            item_ = static_cast<std::uint8_t>(count - 1);
    }

    std::uint8_t Ui::item_count() const noexcept
    {
        if (host_ == nullptr)
            return 0;

        switch (screen_)
        {
        case Screen::menu:
            return 5;
        case Screen::pets:
            return host_->pet_count();
        case Screen::network:
            return 4;
        case Screen::networks:
            return host_->network_count();
        case Screen::clock:
            return 3;
        case Screen::manual:
            return 5;
        case Screen::sleep:
            return host_->sleep_policy_count();
        case Screen::update:
            return 2;
        default:
            return 0;
        }
    }

    const char *Ui::item_label(std::uint8_t index) const noexcept
    {
        if (host_ == nullptr)
            return "";

        switch (screen_)
        {
        case Screen::menu:
            if (index == 0)
                return "宠物";
            if (index == 1)
                return "网络";
            if (index == 2)
                return "时间";
            if (index == 3)
                return "休眠";
            return "更新";
        case Screen::pets:
            return host_->pet_name(index);
        case Screen::network:
            if (index == 0)
                return "手机配网";
            if (index == 1)
                return "扫描网络";
            if (index == 2)
                return "断开连接";
            return "串口配网";
        case Screen::networks:
            return host_->network_name(index);
        case Screen::clock:
            if (index == 0)
                return host_->clock_auto_sync() ? "自动校时 开" : "自动校时 关";
            if (index == 1)
                return "时区";
            return "手动校时";
        case Screen::sleep:
            return host_->sleep_policy_label(index);
        case Screen::update:
            return index == 0 ? "检查更新" : "开始更新";
        case Screen::manual:
        {
            if (index >= 5)
                return "";
            static const char *prefixes[5] = {"年 ", "月 ", "日 ", "时 ", "分 "};
            const unsigned values[5] = {
                static_cast<unsigned>(manual_.year),
                static_cast<unsigned>(manual_.month),
                static_cast<unsigned>(manual_.day),
                static_cast<unsigned>(manual_.hour),
                static_cast<unsigned>(manual_.minute),
            };
            if (index == 0)
                std::snprintf(manual_labels_[index], sizeof(manual_labels_[index]),
                              "%s%04u", prefixes[index], values[index]);
            else
                std::snprintf(manual_labels_[index], sizeof(manual_labels_[index]),
                              "%s%02u", prefixes[index], values[index]);
            return manual_labels_[index];
        }
        default:
            return "";
        }
    }

    const char *Ui::title() const noexcept
    {
        switch (screen_)
        {
        case Screen::setup:
            return "配网";
        case Screen::menu:
            return "菜单";
        case Screen::pets:
            return "宠物";
        case Screen::network:
        case Screen::networks:
            return "网络";
        case Screen::clock:
            return "时间";
        case Screen::manual:
            return "手动校时";
        case Screen::sleep:
            return "休眠";
        case Screen::update:
            if (host_->ota_checking())
                return "更新";
            return host_->ota_busy() ? "保持供电" : "更新";
        default:
            return "";
        }
    }

    const char *Ui::notice_text() const noexcept
    {
        switch (notice_)
        {
        case Notice::need_password:
            return "需要密码";
        case Notice::connect_failed:
            return "连接失败";
        case Notice::scan_failed:
            return "扫描失败";
        case Notice::provision:
            return "串口配置";
        default:
            return "";
        }
    }

    int Ui::body_top(int height) const noexcept
    {
        (void)height;
        if (screen_ == Screen::network)
            return 58;
        if (screen_ == Screen::update)
            return kNavHeight + 4 + 16;
        return kNavHeight + kBodyGap;
    }

    int Ui::visible_rows(int height) const noexcept
    {
        return (height - body_top(height)) / kRowHeight;
    }

    void Ui::draw_setup(std::uint16_t *frame, int width, int height) noexcept
    {
        if (host_->provision_active() && !host_->provision_connected())
        {
            ensure_qr(host_->provision_qr());
            if (qr_.size > 0)
                draw_qr(frame, width, height);
            else
                draw_center(frame, width, height, 42, host_->provision_state(), kText);

            const char *url = host_->provision_url();
            if (url != nullptr && url[0] != '\0')
                draw_center(frame, width, height, height - kRowHeight, url, kText);
            return;
        }

        draw_center(frame, width, height, 38, host_->provision_state(), kText);

        const char *ip = host_->provision_ip();
        if (ip != nullptr && ip[0] != '\0' && std::strcmp(ip, "0.0.0.0") != 0)
            draw_center(frame, width, height, 60, ip, kMuted);

        if (host_->provision_connected())
            draw_center(frame, width, height, 80, "pet.local/panel", kMuted);
        else
            draw_center(frame, width, height, 94, "重新进入配网", kMuted);
    }

    void Ui::ensure_qr(const char *text) noexcept
    {
        if (text == nullptr)
        {
            qr_cache_[0] = '\0';
            qr_.size = 0;
            return;
        }

        if (std::strncmp(qr_cache_, text, sizeof(qr_cache_) - 1) == 0)
            return;

        std::strncpy(qr_cache_, text, sizeof(qr_cache_) - 1);
        qr_cache_[sizeof(qr_cache_) - 1] = '\0';

        if (std::strlen(text) > 53)
        {
            qr_.size = 0;
            return;
        }

        if (qrcode_initText(&qr_, qr_data_, 3, ECC_LOW, text) != 0)
            qr_.size = 0;
    }

    void Ui::draw_qr(std::uint16_t *frame, int width, int height) noexcept
    {
        const int modules = qr_.size;
        if (modules <= 0)
            return;

        int scale = 3;
        while (scale > 1 && modules * scale + 6 > width)
            --scale;

        const int size = modules * scale;
        const int total = size + 6;
        const int x = (width - total) / 2;
        int y = kNavHeight + 1;
        if (y + total > height - kRowHeight)
            y = height - kRowHeight - total;
        if (y < kNavHeight)
            y = kNavHeight;

        fill_rect(frame, width, height, x, y, total, total, 0xFFFF);
        for (int my = 0; my < modules; ++my)
        {
            for (int mx = 0; mx < modules; ++mx)
            {
                if (!qrcode_getModule(&qr_, static_cast<std::uint8_t>(mx),
                                      static_cast<std::uint8_t>(my)))
                    continue;
                fill_rect(frame, width, height, x + 3 + mx * scale, y + 3 + my * scale,
                          scale, scale, 0x0000);
            }
        }
    }
}
