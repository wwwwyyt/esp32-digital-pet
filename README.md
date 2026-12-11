# ESP32-C3 电子宠物

基于 ESP32-C3 Super Mini 与 ST7735 彩屏的电子宠物固件。

## 硬件

- ESP32-C3 Super Mini
- ST7735 1.8 寸 TFT，128×160，横屏使用（160×128）
- 接线：MOSI 7、SCLK 6、CS 10、DC 5、RST 3、BL 1
- 板载 LED：GPIO8，低电平点亮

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
- 板载 LED 闪烁

当前示例行为：空闲 5 秒后原地旋转两圈，随后继续空闲游动。

## 资源生成

```bash
python tools/mono2c.py assets/fish.png --width 160 --name fish
python tools/font2c.py assets/font/hud --out src/gfx/fonts/font16 --name kFont16
```

## PC 端测试

在已初始化 MSVC 环境的命令行中：

```bat
tools\build_checks.cmd
build\rule_check.exe
build\action_check.exe
build\text_check.exe build
```

`src/effect` 与 `src/sky` 为早期实验代码，不参与编译。
