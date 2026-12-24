# ESP32-C3 电子宠物

基于 ESP32-C3 Super Mini 与 ST7735 彩屏的电子宠物固件。

该项目几乎完全使用 AI 完成。

## 硬件

- ESP32-C3 Super Mini
- ST7735 1.8 寸 TFT，128×160，横屏使用（160×128）；显示视口为 128×128 正方形，默认居中，可通过接口调整位置
- 屏幕接线：MOSI 7、SCLK 6、CS 10、DC 5、RST 3、BLK 1（背光控制必须接 GPIO1，不能悬空；低电平关闭背光）
- 板载 LED：GPIO8，低电平点亮
- 4 键模块：K1 确定、K2 前进、K3 后退、K4 返回，分别接 GPIO0、GPIO2、GPIO4、GPIO20；另一端接 GND，空闲高电平、按下低电平，程序使用内部上拉

> GPIO2 是 ESP32-C3 的启动绑带脚，上电或复位时不要按住 K2。GPIO20 为 UART0，使用 USB CDC 串口不受影响。

## 构建与烧录

```bash
pio run
pio run -t upload
pio device monitor
```

## 当前能力

- 1bpp 单色精灵绘制，支持绕竖直轴的伪 3D 透视、缩放与水平镜像
- 缓动曲线：线性、正弦、二次、三次、梯形、阶跃
- 动作队列：按序执行，支持插队、抢占与通道掩码（位置、转角、缩放）
- 触发器与规则表：计时器、事件队列、条件判断、优先级裁决
- 动作结束与空闲运动无缝衔接
- 空闲游动：屏幕内随机选点、分段移动、自动朝向
- HUD：UTF-8 文本、16px 字库、对齐与整数倍缩放
- 方形视口：160×128 横屏内 128×128 显示区，默认居中，支持调整可视区域位置
- 联网时钟：SNTP 自动校时，宠物界面显示 32px 时间（16px 字库 2 倍）与 16px 日期/星期
- 时间配置：菜单中可切换自动校时、时区（UTC-12 到 UTC+14）与手动校时
- 4 键菜单界面：导航栏 + 列表，支持滚动与选中高亮
- 宠物切换：鱼、虾、萨卡班甲鱼；当前选中的宠物保存在 NVS，重启/断电后恢复
- 手机配网：设备热点、屏幕二维码、移动端暗黑配网页
- 网页操纵面板：四键（前进/后退/确定/返回）+ 当前界面状态镜像，配网热点和家庭 WiFi 都可访问
- WiFi：扫描、连接、断开、状态显示，凭据保存到 NVS
- 低功耗：休眠时间可选 15 秒、30 秒、1 分钟、5 分钟或常亮；仅 K1（GPIO0）可唤醒
- 板载 LED 闪烁
- OTA：菜单手动检查 GitCode Release 清单，验证 ECDSA P-256 签名和 SHA-256 后写入备用分区
- 启动健康确认：OTA 后首次启动观察 20 秒，失败则回滚

当前示例行为：空闲 5 秒后原地旋转两圈，随后继续空闲游动。

## 界面与操作

确定键打开/进入，返回键返回上一级；前进/后退移动选择。宠物画面用前进/后退键切换宠物，返回键进入菜单，确定键不执行操作。

长按确定键 800ms 可切换屏幕上下镜像；网页面板长按“确定”等效。镜像状态保存在 NVS，断电重启后保留。

## 显示视口接口

`TftScreen` 提供 `set_view_position(x, y)`，用于把 128×128 可视区域移动到屏幕上的指定位置。坐标是视口左上角相对于物理屏幕左上角的像素位置；越界值会被限制在屏幕范围内，移动后会清除屏幕。

可在 `src/main.cpp` 中修改两个配置常量（默认 `-1` 表示居中）：

```cpp
constexpr std::int16_t kViewPositionX = 0;
constexpr std::int16_t kViewPositionY = 0;
```

也可以在 `tft_screen.init(...)` 之后直接调用：

```cpp
tft_screen.set_view_position(0, 0);
```

当前 160×128 横屏下，X 有效范围是 `0..32`，Y 有效范围是 `0`；默认居中位置是 `(16, 0)`。`view_x()`、`view_y()` 可查询当前视口位置。

菜单“时间”页中：确定切换自动校时，移动到“时区”后按确定按小时循环切换；时区保存在 NVS。

“手动校时”页显示年/月/日/时/分五行：前进/后退调整当前字段，确定进入下一字段，在“分”上按确定保存并返回时间页；返回键取消。手动时间写入系统时钟，重启后不保留；自动校时开启且联网时，SNTP 仍可能覆盖手动时间。

- 宠物：鱼、虾、萨卡班甲鱼
- 网络：手机配网、扫描网络、断开连接、串口配网
- 时间：自动校时开关、时区选择、手动校时
- 休眠：15 秒、30 秒、1 分钟、5 分钟、常亮
- 更新：检查更新、开始更新

设备开机默认进入宠物画面。按返回键进入菜单；只有从“网络 → 手机配网”进入设置页时才启动热点并显示二维码。

无按键操作达到“休眠”设置的时间后设备进入深睡，按 K1（确定键）唤醒；K2/K3/K4 不会唤醒。深睡期间 WiFi 关闭，唤醒后重新启动并尝试连接已保存的网络；配网热点运行期间不会休眠。选择“常亮”时不进入深睡。

当前 Super Mini 没有 VBUS 检测电路，无法可靠区分 USB 供电和电池供电；USB CDC 的“已连接”只表示有 USB 数据主机，不能用于判断供电来源，因此目前只有一套休眠策略。

扫描列表中的 `*` 表示加密网络。加密网络只有在保存过同一 SSID 的密码时才能直接连接。

## OTA 更新

1. 设备先连接 WiFi。
2. 进入菜单“更新”，选择“检查更新”；检查期间状态栏显示“检查中.”、“检查中..”、“检查中...”轮换动画。
3. 发现新版本后选择“开始更新”。
4. 更新期间标题变为“保持供电”，设备不会进入深睡，并显示下载进度。
5. 下载完成后校验 SHA-256 并写入备用 OTA 分区，成功后自动重启。

当前固件只能从支持 OTA 的版本开始更新，因此第一次需要先通过 USB 烧录一次带 OTA 的固件。

当前设备通过 **GitCode Release 的固定 tag `ota`** 读取 OTA 文件，不走 API 限流接口。需要在 GitCode 仓库中创建一个 tag 为 `ota` 的 Release，并上传 `manifest.json`、`manifest.sig`、`firmware.bin`。

清单地址：

```text
https://gitcode.com/wwwwyyt/esp32-digital-pet/releases/download/ota/manifest.json
```

清单包含版本、固件 URL、大小和 SHA-256；同目录下还有清单签名 `manifest.sig`。设备使用内置公钥验证签名，验证通过后才解析清单和下载固件。

GitCode 发布流程：

1. 修改 `version.txt` 为版本号，例如 `0.1.7`。
2. 构建：

```bash
pio run
```

3. 将 `.pio/build/esp32c3/firmware.bin` 复制为 `ota/firmware.bin`。
4. 生成指向 GitCode 原始文件的清单：

```bash
python tools/make_manifest.py v0.1.7 wwwwyyt/esp32-digital-pet ota/firmware.bin ota/manifest.json https://gitcode.com/wwwwyyt/esp32-digital-pet/releases/download/ota/firmware.bin
```

5. 使用本机私钥签名：

```bash
python tools/sign_manifest.py ota/manifest.json "C:/Users/we/.config/esp32-digital-pet/ota-signing-key.pem" ota/manifest.sig
```

6. 提交并推送 `ota/` 目录到 GitCode 的 `main` 分支。

签名脚本依赖系统已安装的 `openssl`。

也可以使用自动脚本完成构建、清单生成、签名和验签：

```bash
python tools/release_ota.py --version 0.1.7
```

脚本会：

- 将版本写入 `version.txt`
- 调用 PlatformIO 构建固件
- 写入 `ota/firmware.bin`
- 生成 `ota/manifest.json`
- 使用本机私钥生成 `ota/manifest.sig`
- 自动验证签名

默认私钥路径是 `C:/Users/we/.config/esp32-digital-pet/ota-signing-key.pem`，可以用 `--key` 覆盖。`--out` 可以修改输出目录，`--url` 可以修改清单中的固件地址。脚本不会自动提交 Git，也不会自动上传 GitCode Release。

GitHub Releases 和 `.github/workflows` 仍保留作为代码备份/历史发布渠道，但当前设备更新源是 GitCode。

设备端清单获取地址：

```text
https://gitcode.com/wwwwyyt/esp32-digital-pet/releases/download/ota/manifest.json
```


也可以在仓库中直接查看/下载 `ota/manifest.json`、`ota/manifest.sig` 和 `ota/firmware.bin`。

私钥只保存在本机，不能提交到仓库，也不要放进设备；请离线备份。若私钥丢失，后续无法再签出新固件，只能通过 USB 重新烧录。

新固件 OTA 后第一次启动会进入健康观察期：

- 观察期为 20 秒
- 期间禁止进入深睡，也不能再次发起 OTA
- 启用循环任务看门狗；主循环卡死会触发复位
- 启动崩溃、看门狗复位或在观察期内断电，下一次启动会回滚到旧固件
- 20 秒内运行正常后，才标记新固件有效

因此更新重启后至少等待 20 秒再断电。健康确认只覆盖启动和早期运行稳定性，不保证新固件所有业务功能都正确。

当前阶段 TLS 尚未配置证书校验；签名验证用于保证清单来源和完整性。

检查失败时界面会区分“网络失败”“清单无效”“签名无效”；串口会输出 `OTA fetch` 的 URL、HTTP 状态码和错误信息，便于定位网络或格式问题。

## 手机配网

1. 在设备上按返回键进入菜单，选择“网络 → 手机配网”，设备启动热点并显示二维码。
2. 手机扫描二维码加入 `Pet-XXXX` 热点；也可以手动连接，热点密码由二维码给出。
3. 浏览器打开 `192.168.4.1`。
4. 选择或手动输入 WiFi，用手机键盘输入密码；页面上的“扫描附近网络”可刷新列表。
5. 设备保存凭据到 NVS 并连接，成功后自动关闭热点。

配网期间设备会断开原有 WiFi 连接，热点名和密码每次启动随机生成。配网页位于 `src/net/provision_page.h`。

## 网页操纵面板

设备联网后打开 `http://pet.local/panel`；配网热点下打开 `http://192.168.4.1/panel`。

面板只同步界面状态（标题、列表、选中项、通知），不传输像素；Web 端按键通过 `/api/key` 注入现有按键队列。页面源文件为 `src/net/panel_page.html`，内嵌版本为 `src/net/panel_page.h`。

面板无登录鉴权，同一局域网内可控制设备。若网络环境不支持 mDNS，可用设备 IP 加 `/panel` 访问。

## 串口配置

通过 USB 串口保存凭据并连接：

```text
wifi <ssid> <password>
wifi <ssid>
wifi on
wifi off
status
```

也可以用串口模拟按键：

```text
key forward|backward|confirm|back
key long
keys
```

`keys` 会打印当前识别极性、`K1`–`K4` 的原始电平（`raw`，高电平为 1）和消抖后的逻辑按下状态（`pressed`），便于排查接线。按键在启动时会先采样一次，因此上电时已按住或刚接上线不会产生按键事件。

如果换成高电平有效的按键模块，在 `platformio.ini` 的 `build_flags` 中加入 `-DPET_BUTTON_ACTIVE_LOW=0`。

## 资源生成

```bash
python assets/font/gen_bitmap_font.py assets/font/chars_hud.txt -o assets/font/hud --font assets/font/wqy-unibit-hud.bdf --preview
python tools/font2c.py assets/font/hud --out src/gfx/fonts/font16 --name kFont16 --line-height 16
python tools/mono2c.py assets/fish.png --width 160 --name fish
python tools/mono2c.py assets/sacabam.png --name sacabam
```

16px 主字库使用文泉驿 Unibit（WenQuanYi Unibit）16px BDF 生成；宠物界面的时间使用该字库的 2 倍缩放。`wqy-unibit-hud.bdf` 是从完整字体提取的工程用字形子集。

## PC 端测试

在已初始化 MSVC 环境的命令行中：

```bat
tools\build_checks.cmd
build\rule_check.exe
build\action_check.exe
build\text_check.exe build
build\ui_check.exe build
build\clock_check.exe
build\clock_view_check.exe build/clock_pet.ppm
build\font_preview.exe build/font_preview.ppm
```

`build/ui_*.ppm` 是配网页、菜单、网络页与扫描列表的渲染输出；`build/clock_pet.ppm` 是宠物界面叠加时钟的渲染输出。

`src/effect` 与 `src/sky` 为早期实验代码，不参与编译。
