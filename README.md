# ESP32-C3 电子宠物

基于 ESP32-C3 Super Mini 与 ST7735 彩屏的电子宠物固件。

## 硬件

- ESP32-C3 Super Mini
- ST7735 1.8 寸 TFT，128×160，横屏使用（160×128）
- 屏幕接线：MOSI 7、SCLK 6、CS 10、DC 5、RST 3、BL 1
- 板载 LED：GPIO8，低电平点亮
- 5 键模块：K1–K5 分别接 GPIO4、GPIO2、GPIO0、GPIO20、GPIO21，另一端接 GND，低电平有效

> GPIO2 是 ESP32-C3 的启动绑带脚，上电或复位时不要按住 K2。GPIO20/21 为 UART0，使用 USB CDC 串口不受影响。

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
- 5 键菜单界面：导航栏 + 列表，支持滚动与选中高亮
- 宠物切换：鱼、虾
- WiFi：扫描、连接、断开、状态显示，凭据保存到 NVS
- 板载 LED 闪烁

当前示例行为：空闲 5 秒后原地旋转两圈，随后继续空闲游动。

## 界面与操作

确认或右键打开菜单，左键返回；上/下选择，确认或右键进入。

- 宠物：鱼、虾
- 网络：扫描网络、断开连接、串口配网

扫描列表中的 `*` 表示加密网络。加密网络只有在保存过同一 SSID 的密码时才能直接连接。

## 网络配置

通过 USB 串口保存凭据并连接：

```text
wifi <ssid> <password>
wifi <ssid>
wifi on
wifi off
status
```

按钮到货前可用串口模拟按键：

```text
key up|down|left|right|ok
```

## 资源生成

```bash
python assets/font/gen_bitmap_font.py assets/font/chars_hud.txt -o assets/font/hud --font assets/font/wqy.bdf --preview
python tools/font2c.py assets/font/hud --out src/gfx/fonts/font16 --name kFont16
python tools/mono2c.py assets/fish.png --width 160 --name fish
```

## PC 端测试

在已初始化 MSVC 环境的命令行中：

```bat
tools\build_checks.cmd
build\rule_check.exe
build\action_check.exe
build\text_check.exe build
build\ui_check.exe build
```

`build/ui_*.ppm` 是菜单、网络页与扫描列表的渲染输出。

`src/effect` 与 `src/sky` 为早期实验代码，不参与编译。
