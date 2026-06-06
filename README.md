<!-- LOGO -->
<p align="center">
  <img src="pics/clawd_mochi_banner.png" alt="Clawd Mochi Logo" width="700"/>
</p>

> 🔗 原项目地址：[https://github.com/yousifamanuel/clawd-mochi](https://github.com/yousifamanuel/clawd-mochi)

# Clawd Mochi 🦀🤖

一个实体桌面伴侣，灵感来自 **Clawd** —— Anthropic 旗下 Claude Code 的像素螃蟹吉祥物。ESP32-C3 驱动 1.54 英寸彩色 TFT 显示屏，并通过内置 WiFi 热点提供手机网页控制器 —— 无需 App，无需联网，无需云服务。

**成本：约 ¥40-50 · 制作时间：约 1 小时 · 难度：入门级**

📦 3D 打印外壳：[MakerWorld](https://makerworld.com/en/models/2559505-clawd-mochi-physical-claude-code-mascot#profileId-2820000)

---

> ⚠️ 这是一个独立的粉丝项目，与 Anthropic 无关，未经其赞助或认可。"Claude" 和 "Clawd" 是 Anthropic 的商标。

---

<p align="center">
  <img src="pics/clawd_mochi_3_4.jpeg" alt="组装好的 Clawd Mochi" width="500"/>
  &nbsp;
  <img src="pics/clawd_mochi_claude_code.jpeg" alt="Claude Code 视图" width="500"/>
</p>

## 功能介绍

Clawd Mochi 放在桌面上，在小彩屏上显示各种动画表情。通过连接它的 WiFi 热点，用手机或浏览器即可控制：

- **可爱哭脸** — 方块眼睛 + 平滑眨眼动画 + 泪滴 + 哭嘴巴
- **开心脸** — 向上弯的眼睛 + 微笑
- **伤心脸** — 向下弯的眼睛 + 眼泪 + 哭嘴巴
- **惊讶脸** — 圆形大眼睛 + O 形嘴巴
- **普通脸** — 方块眼睛 + 一条线嘴巴
- **Claude Code** — 显示 "Claude Code" + 交互式终端
- **画板** — 在手机上画画，实时显示在屏幕上

---

## 零件清单

| 零件 | 规格 | 参考价格 |
| ---- | ---- | -------- |
| ESP32-C3 Super Mini | 带 WiFi 的微控制器 | ¥15-20 |
| ST7789 1.54" TFT | 240×240 SPI 彩屏 | ¥18-25 |
| 8 根短线 | 8-10cm 杜邦线/跳线 | ¥3 |
| 2× M2×6mm 螺丝 | 固定显示屏 | ¥0.5 |
| 双面胶 | 固定内部组件 | ¥0.5 |
| USB-C 数据线 | 供电用 | — |
| 3D 打印外壳 | PLA 或 PETG，约 30g | ¥3-5 |

**总计：约 ¥40-50**

---

## 接线说明

> ⚠️ VCC 只能接 **3.3V**，绝对不能接 5V！SPI 使用 GPIO 8 和 10（硬件 SPI，速度快），不要用 GPIO 6/7。

| 显示屏引脚 | ESP32-C3 GPIO | 建议线色 |
| ---------- | ------------- | -------- |
| VCC | 3V3 | 红色 |
| GND | GND | 黑色 |
| SDA | GPIO 10 (MOSI) | 橙色 |
| SCL | GPIO 8 (SCK) | 绿色 |
| RES | GPIO 2 | 紫色 |
| DC | GPIO 1 | 蓝色 |
| CS | GPIO 4 | 白色 |
| BL | GPIO 3 | 黄色 |

---

## 软件配置

### 第一步 — 安装 Arduino IDE

下载 [Arduino IDE 2.x](https://www.arduino.cc/en/software) 并安装。

### 第二步 — 添加 ESP32 开发板支持

1. 打开 Arduino IDE → **文件 → 首选项**
2. 在「附加开发板管理器网址」中粘贴：
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. 进入 **工具 → 开发板 → 开发板管理器**，搜索 `esp32`，安装 **"esp32 by Espressif Systems"**

### 第三步 — 安装库

进入 **工具 → 库管理器**，安装以下两个库：

- `Adafruit GFX Library`
- `Adafruit ST7735 and ST7789 Library`

### 第四步 — 配置开发板设置

进入 **工具** 菜单，设置：

| 设置项 | 值 |
| ------ | -- |
| 开发板 | ESP32C3 Dev Module |
| USB CDC On Boot | **Enabled** ← 重要！ |
| CPU Frequency | 160 MHz |
| Upload Speed | 921600 |

### 第五步 — 烧录程序

1. 克隆或下载本仓库
2. 用 Arduino IDE 打开 `clawd_mochi/clawd_mochi.ino`
3. 用 USB-C 连接 ESP32
4. 在 **工具 → 端口** 选择正确的端口
5. 点击 **上传**（→ 箭头按钮）
6. 等待出现 "Hard resetting via RTS pin..." 表示成功

---

## 使用方法

### 连接并打开控制器

1. 通过 USB-C 给 ESP32 供电（任何 USB 充电器或充电宝）
2. 等待约 3 秒，开机动画结束
3. 手机或电脑进入 **WiFi 设置**
4. 连接网络：**`ClaWD-Mochi`**，密码：**`clawd1234`**
5. 打开浏览器，访问 **`http://192.168.4.1`**

你会看到网页控制器：

<img src="pics/clawd_mochi_webpage.jpeg" alt="网页控制器" width="500"/>

### 控制器功能

| 按钮/控制 | 功能 |
| --------- | ---- |
| 可爱哭脸 | 显示可爱表情 + 眨眼动画 |
| 开心脸 | 显示开心表情 + 微笑 |
| 伤心脸 | 显示伤心表情 + 眼泪 |
| 惊讶脸 | 显示惊讶表情 + O 形嘴 |
| 普通脸 | 显示普通表情 + 线条嘴 |
| Claude Code | 显示代码界面，打开终端 |
| 画板 | 进入绘画模式，在手机上画画 |
| 速度滑块 | 控制动画速度（慢/正常/快） |
| 背景颜色 | 更改所有视图的背景色 |
| 画笔颜色 | 设置画板的绘画颜色 |
| 屏幕开/关 | 切换背光 |
| ✓ 完成（画板中） | 退出画板模式 |

---

## 3D 外壳

电子元件外壳（主体 + 后盖）在 `clawd_mochi` 模型文件夹中：

| 文件 | 说明 |
| ---- | ---- |
| [`./models/clawd_mochi/clawd_mochi_v1.stl`](./models/clawd_mochi/clawd_mochi_v1.stl) | 主体外壳（含主体和后盖） |

### 打印设置

| 设置 | 值 |
| ---- | -- |
| 材料 | PLA 或 PETG |
| 层高 | 0.15-0.20 mm |
| 填充 | 15% 陀螺仪 |
| 支撑 | 是 — 显示窗口悬垂处需要 |
| 方向 | 正面朝下，平放在打印床上 |

建议颜色：橙色 PLA 做主体，哑光黑色做后盖。

也可以从 MakerWorld 下载模型：[链接](https://makerworld.com/en/models/2559505-clawd-mochi-physical-claude-code-mascot#profileId-2820000)

### 3D Clawd（纯装饰版）

如果只想要一个摆件，可以用单独的 3D Clawd 模型（没有屏幕和电子元件开孔）。

<img src="pics/clawd_3D_squished_eyes_4_3.png" alt="3D 打印 Clawd 模型" width="500"/>

模型文件：

| 文件 | 说明 |
| ---- | ---- |
| [`./models/clawd_3d/clawd_3D_no_AMS.stl`](./models/clawd_3d/clawd_3D_no_AMS.stl) | 原版 Clawd 3D 模型 |
| [`./models/clawd_3d_squished_eyes/clawd_3D_squished_eyes_no_AMS.stl`](./models/clawd_3d_squished_eyes/clawd_3D_squished_eyes_no_AMS.stl) | 眯眼版变体 |

也可以从 MakerWorld 下载：[链接](https://makerworld.com/en/models/2576503-clawd-claude-code-mascot#profileId-2841183)

---

## 组装提示

1. 先打印外壳文件（主体 + 后盖），测试显示屏是否合适，再粘合
2. 焊接前先把 8 根线穿过后面板的槽
3. 用双面胶把 ESP32 固定在后面板内侧
4. 用 2× M2×6mm 螺丝通过边框孔固定显示屏
5. USB-C 线穿过后面板槽，然后扣上后盖

---

## 自定义

### 眼睛大小和位置

编辑 `clawd_mochi.ino` 顶部的常量：

```cpp
#define EYE_W   30    // 眼睛宽度（像素）
#define EYE_H   60    // 眼睛高度（像素）
#define EYE_GAP 120   // 两眼间距
#define EYE_OX  0     // 水平偏移
#define EYE_OY  40    // 垂直偏移（向上）
```

### Logo 动画时长

```cpp
// 在 animLogoReveal() 中 — Logo 动画结束后停留时间
delay(1500);       // 毫秒 — 改这个数字

// 逐笔绘制的速度
delay(speedMs(8)); // 数值越小越快
```

---

## 参与贡献

欢迎贡献！以下是一些方向：

- **新动画** — 添加新表情、过渡效果、待机行为
- **新视图** — 天气显示、时钟、通知徽章、像素画场景
- **声音** — 添加蜂鸣器音效
- **传感器** — 连接触摸传感器或按钮实现物理交互
- **OTA 更新** — 添加无线固件更新
- **MQTT / Home Assistant** — 连接智能家居平台

贡献方式：Fork 本仓库，修改后提交 Pull Request。请保持单文件结构（`clawd_mochi.ino`），方便初学者烧录。

## 许可证

本项目基于 MIT 许可证 — 详见 [LICENSE](LICENSE) 文件。

**注意：** 3D 模型和媒体资源基于 **CC BY-NC-SA 4.0** 许可证。
