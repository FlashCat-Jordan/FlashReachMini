<p align="center">
  <b>中文</b> | <a href="README_EN.md">English</a>
</p>

<p align="center">
  <img src="docs/images/hero.webp" alt="闪猫造物 FlashReachMini" width="56%">
</p>

<h1 align="center">闪猫造物 FlashReachMini</h1>

<p align="center">
  <b>Reachy Mini 风格外观，闪猫自研 ESP32-S3 内核。</b><br>
  会听、会看、会用眼神和 120 套细腻头部动作和你互动的桌面机器人。
</p>

<p align="center">
  <img alt="MCU: ESP32-S3" src="https://img.shields.io/badge/MCU-ESP32--S3-1f6feb?style=flat-square">
  <img alt="ESP-IDF 5.5.x" src="https://img.shields.io/badge/ESP--IDF-5.5.x-black?style=flat-square">
  <img alt="6-DOF Stewart" src="https://img.shields.io/badge/Servos-6--DOF%20Stewart-orange?style=flat-square">
  <img alt="120 Baked Moves" src="https://img.shields.io/badge/Moves-120%20Baked-2ea44f?style=flat-square">
  <img alt="License: CC BY-NC-SA 4.0" src="https://img.shields.io/badge/License-CC%20BY--NC--SA%204.0-ff69b4?style=flat-square">
</p>

<p align="center">
  <a href="#项目介绍"><b>项目介绍</b></a> ·
  <a href="#核心功能"><b>核心功能</b></a> ·
  <a href="#外观展示"><b>外观展示</b></a> ·
  <a href="#硬件规格"><b>硬件规格</b></a> ·
  <a href="#编译与烧录"><b>编译与烧录</b></a> ·
  <a href="#二次开发"><b>二次开发</b></a> ·
  <a href="docs/使用说明.md"><b>使用说明</b></a> ·
  <a href="#开源许可与致谢"><b>许可与致谢</b></a>
</p>

---

## 项目介绍

**FlashReachMini（产品名 ReachMini）** 是闪猫科技（闪猫造物）开源的桌面机器人固件。它运行在**闪猫1号全能机器人开发板（ESP32-S3）**上，通过 **6 颗闪猫自研高性能离合 9g 舵机**组成 6 自由度 Stewart 并联头部平台，配合正面 240×240 单眼表情屏与可选摄像头，实现自然语音对话、眼神交互与多变的头部姿态表达。

外形上，FlashReachMini 复刻自 Pollen Robotics 的 **Reachy Mini**（圆角头部、双天线、大小眼造型与蛋形机身）；软硬件内核则围绕 ESP32-S3 独立构建：

- **独立 C++ 嵌入式固件**：基于 ESP-IDF 开发，不依赖 Linux / Python / Rust 运行栈；
- **离线烘焙运动学**：将 6-DOF Stewart 闭式逆运动学提前烘焙为 `int16` 毫弧度查找表，单片机无需实时算 IK 即可流畅演绎 120 套动作；
- **桌面陪伴体验增强**：内置 1 Hz 自主手势引擎、Reachy 风格单眼 LVGL 动效、局域网网页控制台、关键帧录制烘焙与 6 路舵机独立标定/微调。

> **声明**：本项目为闪猫科技独立项目，与 Pollen Robotics 无关联，未获其授权或背书；“REACHY”为其注册商标。本仓库仅提供固件源码与产品图，**不包含 Reachy Mini 的硬件设计或 CAD 文件**。闪猫原创部分采用 **CC BY-NC-SA 4.0（仅限个人学习与非商业使用）**，上游开源组件保留原许可，详见 [开源许可与致谢](#开源许可与致谢) 与 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

## 核心功能

### 🎙️ AI 语音对话与视觉感知

- **语音唤醒与全双工对话**：支持离线唤醒、自然打断与连续交流；支持 WebSocket / MQTT+UDP 传输，可接入兼容云端或自建 AI 服务端；
- **MCP 工具联动**：大模型可通过设备端 MCP 工具直接触发动作、操控舵机、查询电量与拍照；
- **可选摄像头**：自动识别 **OV2640 / OV3660 / GC2145**，VGA 640×480 等比预览与拍照识图；未安装摄像头时自动跳过。

### 🕺 6 自由度 Stewart 头部 & 120 套动作

- **120 套烘焙动作**：包含 20 套 Reachy Mini 原版经典舞蹈 + 100 套点头、张望、害羞、缩头、转圈、跳舞、弹跳、情绪表达等扩展动作；
- **节拍与次数可调**：支持重复次数（1–10）与 BPM（60–180）调节；
- **安全与校准**：支持头部零位 NVS 标定、6 路舵机独立微调（`-50°～50°`）以及 `700 °/s` 限速保护，防止突发动作抖动。

### 👁️ 单眼表情与自主手势引擎

- **240×240 单眼 UI**：LVGL 绘制白色巩膜、蓝色虹膜、黑色瞳孔与上下眼皮，支持视线游走、随机眨眼及三点状态指示，随待机 / 连接 / 聆听 / 说话状态实时变化；
- **自主手势引擎**：以 1 Hz 轮询对话状态与情绪码，在待机、聆听、说话时自动穿插柔和短动作（待机舒缓、说话克制），可通过指令随时开关。

### 🎛️ 内置网页控制台

设备联网后，在同一 Wi-Fi 下直接浏览器访问 `http://<设备IP>:8080/`（同时暴露 `ws://<设备IP>:8080/ws` JSON-RPC 2.0 接口），无需安装 App：

- **预设动作播放**：挑选 120 套预设动作，设置次数与 BPM，支持随时停止回零；
- **舵机直控与微调**：`s1..s6` 角度直控（`0–180°`，`90°` 为水平）、过渡速度调节、单路 trim 读写与**一键标定零位**；
- **动作录制与导出**：逐帧调整姿态 → 实时预览 → 导出 JSON，交给离线工具烘焙进固件；
- **实时状态与日志**：底部轮询 `moving / idle` 状态并展示 JSON-RPC 通信日志。

> 控制台无登录鉴权，仅适用于可信局域网调试，请勿暴露到公网。完整操作见 [docs/使用说明.md](docs/使用说明.md)。

## 外观展示

<table>
  <tr>
    <td align="center" width="33%"><img src="docs/images/front.webp" alt="正面视图"><br><sub>正面视图 · 大小眼造型</sub></td>
    <td align="center" width="33%"><img src="docs/images/three-quarter.webp" alt="前侧 3/4 视图"><br><sub>前侧 3/4 视图</sub></td>
    <td align="center" width="33%"><img src="docs/images/side.webp" alt="右侧 3/4 视图"><br><sub>右侧 3/4 视图</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/back.webp" alt="后侧视图"><br><sub>后侧视图 · 扬声器开孔</sub></td>
    <td align="center"><img src="docs/images/rear-quarter.webp" alt="后侧 3/4 视图"><br><sub>后侧 3/4 视图</sub></td>
    <td align="center"><img src="docs/images/rear.webp" alt="背面渲染图"><br><sub>背面渲染图</sub></td>
  </tr>
  <tr>
    <td align="center" colspan="3"><img src="docs/images/real-photo.webp" alt="实物实拍" width="240"><br><sub>实物实拍</sub></td>
  </tr>
</table>

> 以上产品图与实物照片由闪猫科技提供；外形复刻自 Reachy Mini，详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

## 硬件规格

| 项目 | 规格 |
|---|---|
| 主控 | ESP32-S3（闪猫1号全能机器人开发板，16 MB Flash，Octal PSRAM） |
| 舵机 | 6 × 闪猫自研高性能离合 9g 舵机（Stewart 平台 `s1..s6`，50 Hz PWM） |
| 显示 | 240×240 SPI LCD（ST7789），单眼表情 UI |
| 音频 | 全双工 I²S 麦克风 + 扬声器，16 kHz |
| 无线 | Wi-Fi 2.4 GHz + BLE 5 |
| 摄像头 | 可选：OV2640 / OV3660 / GC2145 自动识别，VGA 640×480 |
| 按键 | BOOT 键（GPIO0）：配网 / 唤醒 / 打断 |
| 供电 | 锂电池 + USB（支持电量检测） |

- 6 路舵机 GPIO、硬件引脚定义与安全限位提醒见 [docs/硬件与引脚.md](docs/硬件与引脚.md)。
- 舵机接口沿用闪猫1号全能机器人开发板丝印，按顺序对应 Stewart 关节 `s1..s6`，可在 `main/boards/reach-mini/config.h` 中调整。
- 本仓库**不包含**任何 Reachy Mini 硬件设计文件或 3D/CAD 模型。

## 编译与烧录

### 环境要求

- **ESP-IDF 5.5.x**（已于 v5.5.5 验证；请勿使用 ESP-IDF 6.0.x）
- Python 3.9+、CMake、Ninja（随 ESP-IDF 安装）
- 可传输数据的 USB-C 数据线（首次编译需联网拉取 Component Manager 组件）

### 编译并烧录

```bash
git clone https://github.com/FlashCat-Jordan/FlashReachMini.git
cd FlashReachMini

source ~/esp/esp-idf/export.sh   # 替换为你的 ESP-IDF 5.5.x 路径
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/cu.usbmodemXXXX flash monitor
```

<details>
<summary>默认构建配置与整包合并烧录说明</summary>

- 默认板级：`CONFIG_BOARD_TYPE_REACH_MINI`（仓库精简为仅保留 `reach-mini`）
- 分区方案：`partitions/v2/16m.csv`（16 MB Flash，app 3.9 MB + assets 8 MB）
- 默认语言/唤醒词：简体中文，默认唤醒词 **“你好小智”**（可在 `idf.py menuconfig` 中切换其他 ESP-SR 预训练唤醒词）
- `idf.py flash` 会自动按 `build/flash_args` 烧录 bootloader、分区表、固件与资源分区；如需生成整包镜像：

  ```bash
  idf.py merge-bin
  python -m esptool --chip esp32s3 -p /dev/cu.usbmodemXXXX -b 460800 \
    write_flash 0x0 build/merged-binary.bin
  ```

  > 注意：烧录整包镜像会覆盖 NVS 分区，已保存的 Wi-Fi 与舵机零位标定数据将丢失。

</details>

### 首次开机

1. 上电等待约 10 秒，未配网设备将自动开启配网热点（`Xiaozhi-XXXX`，无密码），手机连接后访问 `192.168.4.1` 配置 2.4 GHz Wi-Fi；
2. 联网后按语音播报或串口日志中的提示完成设备激活，默认语音唤醒词为 **“你好小智”**；
3. 在同一 Wi-Fi 下浏览器打开 `http://<设备IP>:8080/`，**务必先完成「标定零位」**（将头部调至水平后固化零位），再用小幅度动作确认方向与限位。

> 详细图文指引、按键交互、动作录制与常见问题排查见 [docs/使用说明.md](docs/使用说明.md)。

## 二次开发

### 目录结构

```text
FlashReachMini/
├── main/
│   ├── application.cc                 # 主状态机、音频对话、配网与激活流程
│   ├── mcp_server.cc                  # 设备端 MCP 服务与通用工具
│   ├── audio/ display/ protocols/     # 音频链路、LVGL 显示基类、WebSocket/MQTT 协议
│   └── boards/
│       ├── common/                    # 通用板级驱动（Wi-Fi、摄像头、电源等）
│       └── reach-mini/                # FlashReachMini 板级实现
│           ├── config.h               # 引脚定义与 REACHY_STEWART_CONFIG
│           ├── reach_mini_board.cc    # 板级初始化：屏幕、音频、摄像头、控制台
│           ├── motion_controller.cc   # 动作队列、MCP 工具、自主手势引擎
│           ├── reach_mini_display.cc/.h # 单眼显示封装与情绪码映射
│           ├── status_icon_font.c     # 状态栏图标字体
│           ├── reachy_player.cc/.h    # 离线烘焙动作查表播放器
│           ├── reachy_eye.cc/.h       # Reachy 风格单眼 LVGL 绘制
│           ├── reachy_dances_data.h   # 120 套烘焙动作数据（自动生成）
│           ├── reachy_user_moves_data.h # 用户录制动作数据（自动生成）
│           ├── servo_channel.cc/.h    # 闪猫独立舵机 PWM / trim / 限速
│           ├── servo_platform.cc/.h   # 6 路平台 MoveTo / Oscillate
│           └── websocket_control_server.cc # 内置网页控制台（:8080）
├── partitions/v2/16m.csv              # 16 MB 分区表
├── tools/reachy_bake/                 # PC 端动作与关键帧离线烘焙工具
├── docs/                              # 使用说明、硬件引脚、产品图
└── THIRD_PARTY_NOTICES.md             # 第三方许可与致谢
```

### 定制开发

- **新增 / 修改动作**：编辑 `tools/reachy_bake/reachy_dances.*`，或使用网页控制台录制关键帧 JSON，按 [tools/reachy_bake/README.md](tools/reachy_bake/README.md) 重新烘焙后编译固件。当前 app 分区余量约 2%（约 90 KB），扩充大表前建议先执行 `idf.py size` 检查空间。
- **修改引脚与舵机映射**：编辑 `main/boards/reach-mini/config.h` 中的 `CAMERA_VERSION_CONFIG` 与 `REACHY_STEWART_CONFIG`（支持调整 `servo_index`、方向增益 `gain` 和默认零位）。
- **扩展控制台与 MCP 工具**：网页 HTML/JS 位于 `websocket_control_server.cc`，板级 MCP 工具注册在 `motion_controller.cc` 的 `RegisterMcpTools()`。更多板级架构与开发约束见 [main/boards/reach-mini/README.md](main/boards/reach-mini/README.md) 与 [AGENTS.md](AGENTS.md)。

<details>
<summary>查看全部设备端 MCP 工具列表（15 个）</summary>

| 工具 | 说明 | 主要参数 |
|---|---|---|
| `self.reachmini.dance` | 播放预设舞蹈/动作 | `move`（见 `list_dances`）、`cycles` 1–10、`bpm` 60–180 |
| `self.reachmini.list_dances` | 列出 120 个预设动作名 | — |
| `self.reachmini.play_user_move` | 播放用户录制动作 | `name`、`cycles` 1–10 |
| `self.reachmini.list_user_moves` | 列出已烘焙的用户动作 | — |
| `self.reachmini.set_auto_gesture` | 开关自主手势引擎 | `enabled`：true / false |
| `self.reachmini.set_zero` | 将当前位置标定为头部零位 | — |
| `self.reachmini.set_trim` | 保存单路舵机微调 | `servo`：`s1..s6`、`trim_value`：`-50～50` |
| `self.reachmini.get_trims` | 读取 6 路微调 | — |
| `self.reachmini.servo_sequences` | 执行自定义舵机序列 | `sequence`：JSON 字符串 |
| `self.reachmini.action` | 基础动作 | `action`：`home` |
| `self.reachmini.stop` | 立即停止并回零 | — |
| `self.reachmini.get_status` | 查询运动状态 | — |
| `self.reachmini.get_ip` | 查询设备 Wi-Fi IP | — |
| `self.battery.get_level` | 查询电量与充电状态 | — |
| `self.camera.take_photo` | 拍照并识图（需摄像头） | 由服务端下发参数 |

JSON-RPC 调用示例（`ws://<设备IP>:8080/ws`）：

```json
{"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"self.reachmini.dance","arguments":{"move":"simple_nod","cycles":2,"bpm":114}}}
```

</details>

## 开源许可与致谢

FlashReachMini 采用**分层开源许可**（完整说明见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)）：

| 组成部分 | 许可 | 说明 |
|---|---|---|
| **闪猫科技原创部分** | **CC BY-NC-SA 4.0** | 涵盖舵机底层 `servo_channel.*` / `servo_platform.*`、Reachy 集成与自主手势、单眼 UI、网页控制台、动作录制、文档与图片；仅限个人学习与**非商业**使用，商用需另行书面授权，见 [LICENSE](LICENSE) |
| **底层语音与硬件抽象** | **MIT** | 继承自 [xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) 与 [shanmao1-otto](https://github.com/FlashCat-Jordan/shanmao1-otto)，保留原版权与 MIT 许可全文（[licenses/MIT-xiaozhi-esp32.txt](licenses/MIT-xiaozhi-esp32.txt)） |
| **Reachy 动作与运动学** | **Apache-2.0** | 20 个预设舞与闭式逆运动学移植自 Pollen Robotics 的 [reachy_mini_dances_library](https://github.com/pollen-robotics/reachy_mini_dances_library) 与 [reachy_mini_rust_kinematics](https://github.com/pollen-robotics/reachy_mini_rust_kinematics)，见 [licenses/Apache-2.0.txt](licenses/Apache-2.0.txt) |
| **其他第三方组件** | 各自原许可 | Font Awesome 图标（CC BY 4.0 / OFL 1.1）、gifdec（公有领域）等，详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) |

- 本项目外形复刻自 Pollen Robotics 的 [Reachy Mini](https://github.com/pollen-robotics/reachy_mini)（其硬件设计文件为 CC BY-SA-NC，本仓库不含 CAD/硬件文件），与 Pollen Robotics 无任何关联、合作或背书，“REACHY”为其注册商标。
- 本仓库舵机层为闪猫独立实现，**不包含任何 GPL 舵机代码**。

## 相关链接

- 闪猫科技官网：<https://shanmaotech.cn/>
- 闪猫造物 Flashduck：<https://github.com/FlashCat-Jordan/Flashduck>
- 闪猫1号开源开发板：<https://github.com/FlashCat-Jordan/shanmao1-otto>
- 项目文档：[使用说明](docs/使用说明.md) · [硬件与引脚](docs/硬件与引脚.md) · [动作烘焙指南](tools/reachy_bake/README.md) · [板级说明](main/boards/reach-mini/README.md)
