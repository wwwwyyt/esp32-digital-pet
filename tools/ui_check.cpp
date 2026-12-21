#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "input/key.h"
#include "power/sleep_policy.h"
#include "ui/ui.h"

namespace
{
    int fails = 0;

    void expect(bool ok, const char *what)
    {
        if (ok)
            return;
        ++fails;
        std::printf("  FAIL: %s\n", what);
    }

    class FakeHost final : public ui::Host
    {
    public:
        std::uint8_t pet_count() const override { return 3; }
        std::uint8_t current_pet() const override
        {
            return selected < 0 ? 0 : static_cast<std::uint8_t>(selected);
        }

        const char *pet_name(std::uint8_t index) const override
        {
            if (index == 1)
                return "虾";
            if (index == 2)
                return "萨卡班甲鱼";
            return "鱼";
        }

        void select_pet(std::uint8_t index) override { selected = index; }

        void scan_networks() override
        {
            ++scans;
            scanning = true;
        }

        ui::Result connect_network(std::uint8_t index) override
        {
            if (need_password)
                return ui::Result::need_password;
            connects = index;
            connected = true;
            std::snprintf(status, sizeof(status), "已连接");
            std::snprintf(ip, sizeof(ip), "192.168.1.5");
            return ui::Result::started;
        }

        void disconnect_network() override
        {
            ++disconnects;
            connected = false;
            std::snprintf(status, sizeof(status), "未连接");
            std::snprintf(ip, sizeof(ip), "0.0.0.0");
        }

        bool wifi_scanning() const override { return scanning; }
        bool wifi_connected() const override { return connected; }
        const char *wifi_status() const override { return status; }
        const char *wifi_ssid() const override { return "Home"; }
        const char *wifi_ip() const override { return ip; }

        std::uint8_t network_count() const override { return networks; }

        const char *network_name(std::uint8_t index) const override
        {
            static const char *names[3] = {"Home", "Cafe", "Open"};
            return index < 3 ? names[index] : "";
        }

        bool network_secured(std::uint8_t index) const override { return index != 2; }

        bool provision_active() const override { return provisioning; }
        bool provision_connected() const override { return provision_done; }
        const char *provision_state() const override { return provision_done ? "配网成功" : "等待手机"; }
        const char *provision_qr() const override { return "WIFI:T:WPA;S:Pet-TEST;P:abcdefgh;;"; }
        const char *provision_url() const override { return "192.168.4.1"; }
        const char *provision_ip() const override { return provision_done ? "192.168.1.5" : "0.0.0.0"; }
        void start_provisioning() override
        {
            ++provisioning_starts;
            provisioning = true;
        }
        void stop_provisioning() override { provisioning = false; }

        bool clock_auto_sync() const override { return clock_auto; }
        void toggle_clock_auto_sync() override { clock_auto = !clock_auto; }
        const char *clock_timezone_label() const override { return clock_zone; }
        void cycle_clock_timezone() override
        {
            clock_offset += 60;
            if (clock_offset > 840)
                clock_offset = -720;
            std::snprintf(clock_zone, sizeof(clock_zone), "UTC%+d", clock_offset / 60);
        }
        timekeeper::DateTime clock_now() const override { return manual_now; }
        bool set_clock_manual(const timekeeper::DateTime &value) override
        {
            manual_now = value;
            ++manual_sets;
            return true;
        }

        std::uint8_t sleep_policy() const override { return sleep_policy_; }
        void set_sleep_policy(std::uint8_t policy) override { sleep_policy_ = policy; }
        std::uint8_t sleep_policy_count() const override { return power::kSleepPolicyCount; }
        const char *sleep_policy_label(std::uint8_t index) const override
        {
            return power::sleep_policy_label(static_cast<power::SleepPolicy>(index));
        }

        const char *ota_status() const override { return ota_status_; }
        bool ota_busy() const override { return ota_busy_; }
        bool ota_checking() const override { return ota_checking_; }
        void ota_check() override { ++ota_checks; }
        void ota_start() override { ++ota_starts; }

        int selected = -1;
        int scans = 0;
        int connects = -1;
        int disconnects = 0;
        int provisioning_starts = 0;
        bool scanning = false;
        bool connected = false;
        bool need_password = false;
        bool provisioning = true;
        bool provision_done = false;
        bool clock_auto = true;
        int clock_offset = 480;
        char clock_zone[12]{"UTC+8"};
        int manual_sets = 0;
        std::uint8_t sleep_policy_ = 1;
        char ota_status_[32]{"当前 0.1.0"};
        bool ota_busy_ = false;
        bool ota_checking_ = false;
        int ota_checks = 0;
        int ota_starts = 0;
        timekeeper::DateTime manual_now = []()
        {
            timekeeper::DateTime value;
            value.year = 2026;
            value.month = 12;
            value.day = 16;
            value.hour = 19;
            value.minute = 41;
            value.weekday = 3;
            value.valid = true;
            return value;
        }();
        std::uint8_t networks = 3;
        char status[16]{"未连接"};
        char ip[16]{"0.0.0.0"};
    };

    void write_ppm(const char *path, const std::vector<std::uint16_t> &frame, int w, int h)
    {
        FILE *file = std::fopen(path, "wb");
        if (file == nullptr)
            return;

        std::fprintf(file, "P6\n%d %d\n255\n", w, h);
        std::vector<unsigned char> rgb(static_cast<std::size_t>(w) * h * 3);
        for (int i = 0; i < w * h; ++i)
        {
            const std::uint16_t c = frame[static_cast<std::size_t>(i)];
            rgb[static_cast<std::size_t>(i) * 3 + 0] =
                static_cast<unsigned char>(((c >> 11) & 0x1F) * 255 / 31);
            rgb[static_cast<std::size_t>(i) * 3 + 1] =
                static_cast<unsigned char>(((c >> 5) & 0x3F) * 255 / 63);
            rgb[static_cast<std::size_t>(i) * 3 + 2] =
                static_cast<unsigned char>((c & 0x1F) * 255 / 31);
        }
        std::fwrite(rgb.data(), 1, rgb.size(), file);
        std::fclose(file);
    }

    int lit(const std::vector<std::uint16_t> &frame)
    {
        int count = 0;
        for (const std::uint16_t pixel : frame)
            if (pixel != 0)
                ++count;
        return count;
    }

    void capture(ui::Ui &screen, const char *out, const char *name,
                 std::vector<std::uint16_t> &frame)
    {
        screen.draw(frame.data(), 128, 128);
        expect(lit(frame) > 100, name);
        char path[512];
        std::snprintf(path, sizeof(path), "%s/%s.ppm", out, name);
        write_ppm(path, frame, 128, 128);
    }
}

int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : ".";

    expect(input::key_from_name("forward") == input::Key::forward, "前进入参映射");
    expect(input::key_from_name("backward") == input::Key::backward, "后退入参映射");
    expect(input::key_from_name("confirm") == input::Key::confirm, "确定入参映射");
    expect(input::key_from_name("back") == input::Key::back, "返回入参映射");
    expect(input::key_from_name("ok") == input::Key::confirm, "ok 别名映射");
    expect(input::key_from_name("long") == input::Key::confirm_long, "长按入参映射");
    expect(input::key_from_name("unknown") == input::Key::none, "未知键应返回 none");

    FakeHost host;
    ui::Ui screen;
    screen.begin(host);

    expect(!screen.visible(), "默认进入宠物界面");
    {
        const ui::Snapshot snap = screen.snapshot();
        expect(std::strcmp(snap.screen, "pet") == 0, "快照应标记宠物页");
        expect(!snap.visible, "默认宠物页不可见 UI");
        expect(std::strcmp(snap.pet, "鱼") == 0, "初始宠物应为鱼");
    }

    screen.handle(input::Key::forward);
    expect(host.selected == 1, "前进键切换到下一只宠物");
    expect(std::strcmp(screen.snapshot().pet, "虾") == 0, "快照应更新当前宠物");

    screen.handle(input::Key::forward);
    expect(host.selected == 2, "前进键继续切换到第三只宠物");
    expect(std::strcmp(screen.snapshot().pet, "萨卡班甲鱼") == 0, "快照应显示萨卡班甲鱼");

    screen.handle(input::Key::backward);
    expect(host.selected == 1, "后退键回到第二只宠物");
    expect(std::strcmp(screen.snapshot().pet, "虾") == 0, "快照应回到虾");

    screen.handle(input::Key::backward);
    expect(host.selected == 0, "后退键再回到第一只宠物");
    expect(std::strcmp(screen.snapshot().pet, "鱼") == 0, "快照应切回鱼");

    screen.handle(input::Key::confirm);
    expect(std::strcmp(screen.snapshot().screen, "pet") == 0, "宠物页确定键不改变屏幕");

    std::vector<std::uint16_t> frame(128 * 128);

    screen.handle(input::Key::back);
    expect(screen.visible(), "返回键打开菜单");
    {
        const ui::Snapshot snap = screen.snapshot();
        expect(std::strcmp(snap.screen, "menu") == 0, "快照应标记菜单");
        expect(snap.count == 5 && std::strcmp(snap.items[0], "宠物") == 0 && std::strcmp(snap.items[2], "时间") == 0 && std::strcmp(snap.items[3], "休眠") == 0 && std::strcmp(snap.items[4], "更新") == 0, "菜单快照内容");
    }
    capture(screen, out, "ui_menu", frame);

    screen.handle(input::Key::confirm);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    expect(host.selected == 1, "宠物菜单可选中第二只");
    expect(!screen.visible(), "选择宠物后返回主画面");

    screen.handle(input::Key::back);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    expect(screen.visible(), "网络页面可见");
    {
        const ui::Snapshot snap = screen.snapshot();
        expect(std::strcmp(snap.screen, "network") == 0, "快照应标记网络页");
        expect(snap.count == 4 && std::strcmp(snap.items[0], "手机配网") == 0, "网络快照内容");
    }
    capture(screen, out, "ui_network", frame);

    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    expect(host.scans == 1, "确认扫描应调用一次");
    expect(screen.visible(), "扫描列表页可见");

    host.scanning = false;
    {
        const ui::Snapshot snap = screen.snapshot();
        expect(std::strcmp(snap.screen, "networks") == 0, "快照应标记扫描列表");
        expect(snap.count == 3 && snap.secured[0] && !snap.secured[2], "扫描列表加密标记");
    }
    capture(screen, out, "ui_list", frame);

    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    expect(host.connects == 1, "列表选择应连接第二项");

    screen.handle(input::Key::back);
    expect(host.disconnects == 0, "返回不应断开连接");
    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    expect(host.disconnects == 1, "断开连接项应生效");

    screen.handle(input::Key::backward);
    screen.handle(input::Key::confirm);
    expect(host.scans == 2, "再次扫描应生效");

    host.need_password = true;
    screen.handle(input::Key::confirm);
    expect(host.connects == 1, "缺少密码时不应发起连接");
    screen.tick(2000);
    screen.draw(frame.data(), 128, 128);

    screen.handle(input::Key::back);
    screen.handle(input::Key::back);
    screen.handle(input::Key::back);
    expect(!screen.visible(), "三次返回关闭界面");

    screen.handle(input::Key::back);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    screen.handle(input::Key::confirm);
    expect(host.provisioning_starts == 1, "手机配网项应启动热点");
    expect(screen.visible(), "手机配网进入设置界面");
    {
        const ui::Snapshot snap = screen.snapshot();
        expect(std::strcmp(snap.screen, "setup") == 0, "快照应标记配网页");
        expect(snap.visible && snap.count == 0, "配网页无列表项");
    }
    capture(screen, out, "ui_setup", frame);

    screen.handle(input::Key::back);
    expect(!screen.visible(), "设置界面可返回宠物");

    screen.handle(input::Key::back);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    expect(screen.visible(), "时间页面可见");
    {
        const ui::Snapshot snap = screen.snapshot();
        expect(std::strcmp(snap.screen, "clock") == 0, "快照应标记时间页");
        expect(std::strcmp(snap.status, "UTC+8") == 0, "时间页显示时区");
        expect(snap.count == 3 && std::strcmp(snap.items[0], "自动校时 开") == 0 && std::strcmp(snap.items[2], "手动校时") == 0, "时间页项目");
    }
    capture(screen, out, "ui_clock", frame);

    screen.handle(input::Key::confirm);
    expect(!host.clock_auto, "确定键关闭自动校时");
    screen.handle(input::Key::confirm);
    expect(host.clock_auto, "再次确定打开自动校时");
    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    expect(host.clock_offset == 540 && std::strcmp(host.clock_zone, "UTC+9") == 0, "时区循环切换");
    expect(std::strcmp(screen.snapshot().status, "UTC+9") == 0, "时区状态更新");

    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    expect(screen.visible(), "手动校时页面可见");
    {
        const ui::Snapshot snap = screen.snapshot();
        expect(std::strcmp(snap.screen, "manual") == 0, "快照应标记手动校时");
        expect(snap.count == 5 && std::strcmp(snap.items[0], "年 2026") == 0, "手动校时字段");
    }
    capture(screen, out, "ui_manual", frame);

    screen.handle(input::Key::forward);
    expect(std::strcmp(screen.snapshot().items[0], "年 2027") == 0, "前进增加字段");
    screen.handle(input::Key::backward);
    expect(std::strcmp(screen.snapshot().items[0], "年 2026") == 0, "后退减少字段");
    screen.handle(input::Key::confirm);
    screen.handle(input::Key::confirm);
    screen.handle(input::Key::confirm);
    screen.handle(input::Key::confirm);
    screen.handle(input::Key::confirm);
    expect(host.manual_sets == 1, "最后一字段确定保存手动时间");
    expect(std::strcmp(screen.snapshot().screen, "clock") == 0, "保存后返回时间页");

    screen.handle(input::Key::back);
    expect(std::strcmp(screen.snapshot().screen, "menu") == 0, "时间页返回菜单");
    screen.handle(input::Key::forward);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    expect(screen.visible(), "休眠页面可见");
    {
        const ui::Snapshot snap = screen.snapshot();
        expect(std::strcmp(snap.screen, "sleep") == 0, "快照应标记休眠页");
        expect(snap.count == 5 && std::strcmp(snap.items[1], "30秒") == 0, "休眠策略项目");
        expect(snap.selected == 1, "休眠页应选中当前策略");
    }
    capture(screen, out, "ui_sleep", frame);

    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    expect(host.sleep_policy_ == 2, "休眠策略可选择");
    expect(std::strcmp(screen.snapshot().screen, "menu") == 0, "保存休眠策略后返回菜单");

    screen.handle(input::Key::forward);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    {
        const ui::Snapshot snap = screen.snapshot();
        expect(std::strcmp(snap.screen, "update") == 0, "快照应标记更新页");
        expect(std::strcmp(snap.title, "更新") == 0, "更新页标题");
        expect(std::strcmp(snap.status, "当前 0.1.0") == 0, "更新页显示当前版本");
        expect(snap.count == 2 && std::strcmp(snap.items[0], "检查更新") == 0 && std::strcmp(snap.items[1], "开始更新") == 0, "更新页操作");
    }
    capture(screen, out, "ui_update", frame);

    screen.handle(input::Key::confirm);
    expect(host.ota_checks == 1, "检查更新操作");
    screen.handle(input::Key::forward);
    screen.handle(input::Key::confirm);
    expect(host.ota_starts == 1, "开始更新操作");

    host.ota_busy_ = true;
    host.ota_checking_ = true;
    std::strncpy(host.ota_status_, "检查中...", sizeof(host.ota_status_) - 1);
    {
        const ui::Snapshot snap = screen.snapshot();
        expect(std::strcmp(snap.title, "更新") == 0, "检查中标题不显示保持供电");
        expect(std::strcmp(snap.status, "检查中...") == 0, "检查中显示省略号");
    }
    host.ota_checking_ = false;
    std::strncpy(host.ota_status_, "下载 50%", sizeof(host.ota_status_) - 1);
    {
        const ui::Snapshot snap = screen.snapshot();
        expect(std::strcmp(snap.title, "保持供电") == 0, "更新中提醒保持供电");
        expect(std::strcmp(snap.status, "下载 50%") == 0, "更新中显示进度");
    }
    screen.handle(input::Key::back);
    expect(screen.visible(), "更新中忽略按键");

    host.ota_busy_ = false;
    screen.handle(input::Key::back);
    expect(std::strcmp(screen.snapshot().screen, "menu") == 0, "更新页返回菜单");
    screen.handle(input::Key::back);
    expect(!screen.visible(), "菜单返回宠物");

    std::printf("界面状态与导航检查完成\n");
    std::printf("%s\n", fails == 0 ? "全部通过" : "存在失败");
    return fails == 0 ? 0 : 1;
}
