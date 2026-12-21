<p align="center">
  <b>中文</b> | <a href="README_EN.md">English</a>
</p>

<p align="center">
  <img src="docs/images/hero.webp" alt="闪猫造物 FlashReachMini" width="62%">
</p>

<p align="center">
  <sub>产品渲染图 · 外形复刻自 Reachy Mini，内核为全新的 ESP32 固件</sub>
</p>

<h1 align="center">闪猫造物 FlashReachMini</h1>

<p align="center">
  <b>Reachy Mini 的经典外形，闪猫1号的全新内核。</b><br>
  一台由小智 AI 驱动、会听会说、会做 120 套动作的桌面机器人。
</p>

<p align="center">
  <img alt="MCU: ESP32-S3" src="https://img.shields.io/badge/MCU-ESP32--S3-1f6feb?style=flat-square">
  <img alt="ESP-IDF 5.5.x" src="https://img.shields.io/badge/ESP--IDF-5.5.x-black?style=flat-square">
  <img alt="6 servos" src="https://img.shields.io/badge/Servos-6%20Stewart-orange?style=flat-square">
  <img alt="AI: Xiaozhi" src="https://img.shields.io/badge/AI-Xiaozhi-2ea44f?style=flat-square">
  <img alt="License: CC BY-NC-SA 4.0" src="https://img.shields.io/badge/License-CC%20BY--NC--SA%204.0-ff69b4?style=flat-square">
  <img alt="Non-commercial" src="https://img.shields.io/badge/Personal%20%26%20Non--Commercial-important?style=flat-square">
  <img alt="闪猫造物" src="https://img.shields.io/badge/%E9%97%AA%E7%8C%AB%E9%80%A0%E7%89%A9-FlashCat-ff6b35?style=flat-square">
</p>

<p align="center">
  <a href="#项目介绍"><b>项目介绍</b></a> ·
  <a href="#它能做什么"><b>功能</b></a> ·
  <a href="#硬件"><b>硬件</b></a> ·
  <a href="#网页控制台"><b>网页控制台</b></a> ·
  <a href="#快速开始"><b>编译与烧录</b></a> ·
  <a href="#二次开发"><b>二次开发</b></a> ·
  <a href="docs/使用说明.md"><b>使用说明</b></a> ·
  <a href="docs/硬件与引脚.md"><b>硬件与引脚</b></a> ·
  <a href="#开源许可与致谢"><b>许可与致谢</b></a>
</p>

---

## 项目介绍

**FlashReachMini（产品名 ReachMini）** 是闪猫科技（闪猫造物）公开源码的桌面机器人固件（闪猫原创部分采用 CC BY-NC-SA 4.0，仅限个人学习与非商业使用；继承自上游的部分保留原许可）。它运行在**闪猫1号全能机器人开发板（ESP32-S3）**上，驱动 **6 颗闪猫自研高性能离合 9g 舵机**，组成 Reachy Mini 同款的 6 自由度 Stewart 头部平台；正面是一块 240×240 的 Reachy 风格单眼表情屏，可选配摄像头。

外形上，FlashReachMini **基本复刻自 Pollen Robotics 的 Reachy Mini**：圆角头部、两根天线、一大一小双眼造型与蛋形身体；正面的单眼屏负责大眼睛的表情。我们不想把它包装成“灵感来源”——外形就是直接复刻；但它的**内核和 Reachy Mini 完全不同**：

- 它不是 Reachy Mini SDK 的移植，也不运行 Reachy Mini 的 Linux / Python / Rust 软件栈；
- 主控是 ESP32-S3，软件基于**小智 AI（xiaozhi-esp32）**与 ESP-IDF，全部用 C++ 写成；
- Reachy 风格的舞蹈与运动学被**离线烘焙成查找表**，固件运行时只查表，不做实时 IK；
- 增加了**自主手势引擎、内置网页控制台、动作录制与烘焙、6 舵机标定/微调、可选摄像头**等面向闪猫1号硬件的功能；
- 6 颗**闪猫自研高性能离合 9g 舵机**替代了原版方案，整套硬件是闪猫1号的。

一句话：**外壳是 Reachy Mini 的，灵魂是闪猫的。**

> **非官方声明**：本项目是闪猫科技的独立项目，与 Pollen Robotics 没有关联，也没有获得 Pollen Robotics 的授权或背书。“Reachy Mini”名称及相关商标归其权利人所有；`ReachMini` / `FlashReachMini` 是闪猫科技为自家硬件与固件使用的名称。外形来源与许可说明见 [开源许可与致谢](#开源许可与致谢)。
>
> **许可提示**：闪猫原创部分采用 **CC BY-NC-SA 4.0**，仅限个人学习、研究与**非商业**用途；任何商业使用需另行获得闪猫科技（Shanmao Tech）书面授权。继承自小智 AI 的代码保留 MIT，Reachy 动作/运动学数据保留 Apache-2.0；完整范围见 [开源许可与致谢](#开源许可与致谢)。

### 它和 Reachy Mini 的关系

| | Reachy Mini | FlashReachMini |
|---|---|---|
| 身份 | Pollen Robotics 的原版机器人 | 闪猫科技的 ESP32 桌面机器人 |
| 外形 | 原版设计 | **复刻自 Reachy Mini**，不是原创外形 |
| 主控 | 官方方案 | 闪猫1号全能机器人开发板（ESP32-S3） |
| 舵机 | 官方方案 | 6 × 闪猫自研高性能离合 9g 舵机 |
| 软件 | Reachy Mini SDK | 小智 AI + ESP-IDF，独立 C++ 固件 |
| 动作实现 | 官方动作库 | 移植并离线烘焙成 `int16` 查找表，运行时查表 |
| 交互 | 官方 App / SDK | 语音对话、MCP 工具、内置网页控制台 |

## 它能做什么

### 🗣️ 小智 AI 语音交互

- 唤醒词 **“你好小智”**，支持语音对话、打断与连续交互；
- 基于 xiaozhi-esp32，支持 WebSocket / MQTT+UDP 两种协议；
- 可接 [xiaozhi.me](https://xiaozhi.me) 官方服务，也可自建 xiaozhi-esp32-server；
- 云端/模型可通过设备端 MCP 工具直接操控机器人的动作、舵机与拍照（可选摄像头）。

### 🕺 6 自由度 Stewart 头部 + 120 套动作

- 6 颗舵机按 Reachy Mini 同款的 Stewart 并联平台排列，闭式逆运动学在电脑端离线计算；
- **120 套烘焙动作**：20 个 Reachy Mini 原版预设舞 + 100 个闪猫扩展动作（点头、左右看、害羞、躲藏、转圈、跳舞、弹跳、情绪表达等）；
- 支持重复次数（1–10）与 BPM（60–180）调节；
- 6 个舵机可独立直控、微调与零位标定，标定结果保存在 NVS；
- 舵机限速 700 °/s，避免突发动作造成抖动。

### 👁️ Reachy 风格单眼表情屏

- 240×240 单眼 UI：白色巩膜、蓝色虹膜、黑色瞳孔与上下眼皮；
- 视线轨迹、随机眨眼、状态三点指示；
- 状态联动：待机 / 连接中 / 聆听 / 说话 / 空闲；
- 240×240 单眼屏负责大眼睛的表情，配合小眼造型复现 Reachy Mini 的面部气质。

### ✨ 自主手势引擎

- 1 Hz 轮询机器人状态与情绪码，在**待机、聆听、说话**时不定期插入短动作；
- 待机更稀疏、说话时更克制，避免打断对话节奏；
- 可通过 `self.otto.set_auto_gesture` 关闭；关闭后只在被明确要求时动作。

### 🎛️ 内置网页控制台

设备联网后直接打开 `http://<设备IP>:8080/`，无需安装 App：

- 预设舞蹈选择（120 套，带中文名）、次数与 BPM；
- 舵机 s1..s6 直控与过渡时间；
- 微调读取/保存；
- 头部零位标定；
- 动作录制（关键帧）→ 预览 → 导出 JSON → 烘焙进固件；
- 实时日志与状态轮询。

### 🔌 MCP 工具

机器人动作、舵机、摄像头、电量等能力都通过 MCP 工具暴露给大模型，云端或自建服务端可直接调用。详见下方 [MCP 工具](#mcp-工具)。

### 📷 可选摄像头

- 自动识别 OV2640 / OV3660 / GC2145；
- VGA 640×480 采集与等比预览，拍照上传同帧，不裁切；
- 对应 MCP 工具 `self.camera.take_photo`；不装摄像头时自动禁用。

### 🧩 为闪猫1号硬件而生

- 基于闪猫1号全能机器人开发板（ESP32-S3，16 MB Flash，Octal PSRAM）；
- 适配闪猫1号 Otto 摄像头版的 6 路舵机、I²S 音频、240×240 LCD 与摄像头接口；
- 保留板级 ID `otto-robot` 与工程名 `xiaozhi`，以兼容既有硬件抽象与烧录流程。

## 产品图

<table>
  <tr>
    <td align="center" width="33%"><img src="docs/images/front.webp" alt="正面"><br><sub>正面 · 大眼 + 小眼</sub></td>
    <td align="center" width="33%"><img src="docs/images/three-quarter.webp" alt="前侧 3/4"><br><sub>前侧 3/4</sub></td>
    <td align="center" width="33%"><img src="docs/images/side.webp" alt="侧面"><br><sub>侧面</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/back.webp" alt="背面"><br><sub>背面 · 散热/扬声器开孔</sub></td>
    <td align="center"><img src="docs/images/rear-quarter.webp" alt="后侧 3/4"><br><sub>后侧 3/4</sub></td>
    <td align="center"><img src="docs/images/rear.webp" alt="另一侧"><br><sub>另一侧</sub></td>
  </tr>
  <tr>
    <td align="center" colspan="3"><img src="docs/images/real-photo.webp" alt="实物照片" width="220"><br><sub>实物照片（来自闪猫官网）</sub></td>
  </tr>
</table>

> 渲染图与实物照片由闪猫科技提供。外形复刻自 Reachy Mini，详细致谢与许可说明见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

## 硬件

| 项目 | 规格 |
|---|---|
| 主控 | ESP32-S3（闪猫1号全能机器人开发板，16 MB Flash，Octal PSRAM） |
| 舵机 | 6 × 闪猫自研高性能离合 9g 舵机（Stewart 平台 s1..s6，50 Hz PWM） |
| 显示 | 240×240 SPI LCD（ST7789），Reachy 风格单眼表情 |
| 音频 | 全双工 I²S，麦克风 + 扬声器，16 kHz |
| 无线 | Wi-Fi 2.4 GHz + BLE 5 |
| 摄像头 | 可选：OV2640 / OV3660 / GC2145 自动识别，VGA 采集 |
| 按键 | BOOT 键（GPIO0）：配网 / 唤醒 / 打断 |
| 供电 | 锂电池 + USB（按板卡版本，支持电量读取） |

- 6 路舵机的 GPIO、引脚定义与安全限位见 [docs/硬件与引脚.md](docs/硬件与引脚.md)。
- 舵机接口沿用闪猫1号 Otto 摄像头版的丝印（左腿/右腿/左脚/右脚/左手/右手），在 ReachMini 上按顺序对应 `s1..s6`，可通过 `REACHY_STEWART_CONFIG` 调整。
- 本项目**不包含 Reachy Mini 的硬件设计文件/CAD**，仓库中只提供固件源码与产品图。

## 网页控制台

联网后，同一 Wi-Fi 下打开 `http://<设备IP>:8080/`。设备 IP 可从串口日志、路由器或 MCP 工具 `self.otto.get_ip` 获取。

| 面板 | 能力 |
|---|---|
| 预设舞蹈 | 120 套动作选择、次数 1–10、BPM 60–180 |
| 舵机直控 | s1..s6 角度 0–180（90=水平）、过渡时间 100–3000 ms |
| 微调 | 读取/保存每路舵机 trim（-50～50） |
| 标定零位 | 当前 6 舵机位置固化为头部水平零位 |
| 动作录制 | 记录关键帧、预览、清空、导出 JSON |
| 日志 | WebSocket JSON-RPC 请求/返回记录 |

控制台同时提供 `ws://<设备IP>:8080/ws`（JSON-RPC 2.0），与设备 MCP 工具调用一致，可接自定义前端或调试脚本。

> 控制台**没有鉴权**，仅用于可信局域网调试，请不要暴露到公网。完整操作流程见 [docs/使用说明.md](docs/使用说明.md)。

## MCP 工具

| 工具 | 说明 | 主要参数 |
|---|---|---|
| `self.otto.dance` | 播放预设舞蹈/动作 | `move`（见 `list_dances`）、`cycles` 1–10、`bpm` 60–180 |
| `self.otto.list_dances` | 列出 120 个动作名 | — |
| `self.otto.play_user_move` | 播放用户录制动作 | `name`、`cycles` 1–10 |
| `self.otto.list_user_moves` | 列出已烘焙的用户动作 | — |
| `self.otto.set_auto_gesture` | 开关自主手势引擎 | `enabled`：true/false |
| `self.otto.set_reachy_zero` | 把当前舵机位置标定为头部零位 | — |
| `self.otto.set_trim` | 保存单路舵机微调 | `servo`：s1..s6、`trim_value`：-50～50 |
| `self.otto.get_trims` | 读取 6 路微调 | — |
| `self.otto.servo_sequences` | AI 自定义舵机序列（即兴动作） | `sequence`：JSON 字符串 |
| `self.otto.action` | 基础动作（当前仅 `home`） | `action`: `home` |
| `self.otto.stop` | 立即停止并回零 | — |
| `self.otto.get_status` | 查询 moving / idle | — |
| `self.otto.get_ip` | 查询 Wi-Fi IP | — |
| `self.battery.get_level` | 查询电量/充电状态 | — |
| `self.camera.take_photo` | 拍照并识图（需摄像头） | 由摄像头服务配置 |

示例（网页控制台/WebSocket 使用的 JSON-RPC）：

```json
{"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"self.otto.dance","arguments":{"move":"simple_nod","cycles":2,"bpm":114}}}
```

> 动作名故意不内联在 `self.otto.dance` 的描述里，避免 `tools/list` 超过 8000 字节分页限制；先调用 `self.otto.list_dances` 获取完整列表。

## 快速开始

### 环境要求

- **ESP-IDF 5.5.x**（本项目使用 v5.5.5 验证；与 ESP-IDF 6.0.1 的组件依赖树不兼容，详见常见问题）
- Python 3.9+、CMake、Ninja（ESP-IDF 安装脚本会配置）
- 可传输数据的 USB-C 线
- 首次编译需要联网下载 ESP-IDF Component Manager 依赖

### 编译

```bash
git clone https://github.com/FlashCat-Jordan/FlashReachMini.git
cd FlashReachMini

source ~/esp/esp-idf/export.sh   # 本机为 ESP-IDF v5.5.5；换成你的 ESP-IDF 5.5.x 路径
idf.py set-target esp32s3
idf.py build
```

默认配置（由 `sdkconfig.defaults*` 与 Kconfig 默认值决定）：

- 板级：`BOARD_TYPE_OTTO_ROBOT`（仓库只保留 `otto-robot` 一块板）
- 目标：ESP32-S3，16 MB Flash，分区表 `partitions/v2/16m.csv`
- 语言：简体中文
- 唤醒：`CONFIG_USE_AFE_WAKE_WORD=y` + `CONFIG_SR_WN_WN9_NIHAOXIAOZHI_TTS=y`（“你好小智”）
- 工程名/版本：`xiaozhi` / `2.2.6`（保持既有 OTA/板级兼容）

> 如果首次编译后想改语言、唤醒词或其他选项，运行 `idf.py menuconfig`。
> **注意**：当前 app 分区余量约 2%（约 90 KB），增加动作表或新功能前先运行 `idf.py size` 评估空间。

### 烧录

```bash
idf.py -p /dev/cu.usbmodemXXXX flash monitor
```

- `idf.py flash` 会同时烧录 bootloader、分区表、app、assets（表情/提示音/唤醒模型）；
- 整包合并烧录（会覆盖 NVS，Wi-Fi 与标定数据丢失）：

  ```bash
  idf.py merge-bin
  python -m esptool --chip esp32s3 -p /dev/cu.usbmodemXXXX -b 460800 \
    write_flash 0x0 build/merged-binary.bin
  ```

  > 构建产物名以 `build/` 实际输出为准；也可始终使用 `idf.py flash`，它会按 `build/flash_args` 烧录全部分区。

- 烧录后第一次开机、配网与激活流程见 [docs/使用说明.md](docs/使用说明.md)。

### 第一次开机

1. 上电约 10 秒，设备进入配网模式；
2. 手机连热点 `Xiaozhi-XXXX`（无密码），打开 `192.168.4.1` 配置 2.4 GHz Wi-Fi；
3. 联网后按语音播报/串口日志中的激活码到 <https://xiaozhi.me> 激活；
4. 说 **“你好小智”** 唤醒；
5. 同一 Wi-Fi 下打开 `http://<设备IP>:8080/`，先完成 **标定零位**，再玩舞蹈与动作。

> 首次使用务必先标定零位，否则烘焙动作会偏。步骤见 [docs/使用说明.md](docs/使用说明.md#第一次使用先标定零位)。

## 二次开发

### 项目结构

```text
FlashReachMini/
├── main/
│   ├── application.cc              # 小智 AI 应用主流程、状态机、配网/激活
│   ├── mcp_server.cc               # 设备端 MCP 服务
│   ├── audio/                      # 音频链路、AFE、唤醒词、编解码
│   ├── display/                    # LVGL 显示、字体、表情基础
│   ├── protocols/                  # WebSocket / MQTT 传输
│   └── boards/
│       ├── common/                 # 通用板级能力：Wi-Fi、摄像头、电池等
│       └── otto-robot/             # 闪猫1号 / FlashReachMini 板级
│           ├── config.h            # 引脚、Stewart 平台配置、摄像头/屏幕参数
│           ├── otto_controller.cc  # 动作队列、MCP 工具、自主手势引擎
│           ├── reachy_player.cc    # 烘焙表播放（查表）
│           ├── reachy_eye.cc       # Reachy 风格单眼
│           ├── reachy_dances_data.h # 120 套烘焙动作（自动生成）
│           ├── reachy_user_moves_data.h # 用户录制动作（自动生成）
│           ├── servo_channel.cc/h  # 单路舵机 PWM / trim / 限速
│           ├── servo_platform.cc/h # 6 路平台 MoveTo / Oscillate
│           └── websocket_control_server.cc  # 内置网页控制台
├── partitions/v2/16m.csv           # 16 MB 分区表（app 3.9 MB + assets 8 MB）
├── scripts/                        # 小智固件工具（资源/语言/音频）
├── tools/reachy_bake/              # 动作/关键帧离线烘焙工具
├── docs/                           # 使用说明、硬件与引脚、产品图
├── sdkconfig.defaults*             # 默认配置
└── THIRD_PARTY_NOTICES.md          # 第三方许可与致谢
```

### 改动作 / 加动作

- 复刻/扩展 Reachy 动作：修改 `tools/reachy_bake/reachy_dances.cc/.h` 后运行 `bake`，再重新编译；
- 舵机底层：`servo_channel.*` / `servo_platform.*` 为闪猫独立实现（PWM、trim、限速、余弦缓动与振荡），不再使用 OttoDIY 的 GPL 模块；
- 用户动作：网页控制台录制 → 导出 JSON → `bake_keyframes.cc`；
- 详见 [tools/reachy_bake/README.md](tools/reachy_bake/README.md)。

### 改引脚 / 舵机映射

编辑 `main/boards/otto-robot/config.h`：

- `CAMERA_VERSION_CONFIG` / `NON_CAMERA_VERSION_CONFIG`：主控引脚；
- `REACHY_STEWART_CONFIG`：`servo_index`（Stewart 关节到舵机的映射）、`gain`（方向/比例）、`default_center_deg`（默认零位）。

### 改网页控制台 / MCP

- 控制台 HTML/JS 内嵌在 `main/boards/otto-robot/websocket_control_server.cc`，改完重新编译即可；
- 板级 MCP 工具在 `otto_controller.cc` 的 `RegisterMcpTools()` 中注册；通用工具在 `main/mcp_server.cc`；
- 动作名不要内联进 MCP 描述（避免 `tools/list` 分页超限），用 `list_dances` / `list_user_moves` 动态返回。

### 给 AI 助理的开发约束

仓库包含 [AGENTS.md](AGENTS.md)，记录了板级身份、构建方式和安全约束，方便 Codex / Claude Code / WorkBuddy 等工具协作开发。

## 开源许可与致谢

FlashReachMini 采用**分层许可**（详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)）：

- **闪猫科技原创部分**（Reachy 风格动作集成与适配、舵机通道/平台、单眼 UI、网页控制台、用户动作录制、文档与图片等）：**CC BY-NC-SA 4.0** —— 署名、**非商业性使用**、相同方式共享。个人学习与研究自由使用，**商业使用需另行获得闪猫科技书面授权**。见 [LICENSE](LICENSE)。
- **小智 AI / xiaozhi-esp32**（MIT）：语音交互、协议、MCP、显示与音频基础能力：<https://github.com/78/xiaozhi-esp32>。原版权与 MIT 全文见 [licenses/MIT-xiaozhi-esp32.txt](licenses/MIT-xiaozhi-esp32.txt)。
- **闪猫1号 Otto 摄像头版 / shanmao1-otto**（MIT）：板级、摄像头、显示/音频与舵机硬件适配基础：<https://github.com/FlashCat-Jordan/shanmao1-otto>。
- **Reachy Mini**（Pollen Robotics）—— **外形来源**：<https://github.com/pollen-robotics/reachy_mini>
  - 外形为复刻；本项目与 Pollen Robotics 无关联，也未获得官方授权或背书；“REACHY”是 Pollen Robotics 在美国注册的商标（Reg. No. 7511065）；
  - Reachy Mini 的硬件设计文件采用 **CC BY-SA-NC** 许可；本仓库不包含其 CAD/硬件设计文件；
  - 动作/运动学代码与烘焙数据来自以下 **Apache-2.0** 项目：
    - [reachy_mini_dances_library](https://github.com/pollen-robotics/reachy_mini_dances_library)（20 个预设舞）
    - [reachy_mini_rust_kinematics](https://github.com/pollen-robotics/reachy_mini_rust_kinematics)（闭式逆运动学）
  - 相关移植代码与衍生数据保留 Apache License 2.0；全文见 [licenses/Apache-2.0.txt](licenses/Apache-2.0.txt)。
- **舵机底层**：`main/boards/otto-robot/servo_channel.*` 与 `servo_platform.*` 为闪猫独立实现，按 CC BY-NC-SA 4.0 授权；本仓库不包含 GPL 舵机代码。
- **其他**：Font Awesome 图标（CC BY 4.0 / OFL 1.1）、gifdec（公有领域）、部分脚本（Apache-2.0）等，详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

完整第三方声明、外形/商标说明与免责声明见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。欢迎 Issue / PR 补充遗漏的署名。

## 相关链接

- 闪猫科技官网：<https://shanmaotech.cn/>
- 闪猫造物 Flashduck：<https://github.com/FlashCat-Jordan/Flashduck>
- 闪猫1号 Otto 摄像头版：<https://github.com/FlashCat-Jordan/shanmao1-otto>
- 小智 AI：<https://github.com/78/xiaozhi-esp32>
- Reachy Mini：<https://github.com/pollen-robotics/reachy_mini>
- 使用说明：[docs/使用说明.md](docs/使用说明.md)
- 硬件与引脚：[docs/硬件与引脚.md](docs/硬件与引脚.md)
- 烘焙工具：[tools/reachy_bake/README.md](tools/reachy_bake/README.md)
- 第三方许可：[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)

---

<p align="center">
  <sub>闪猫造物 · FlashReachMini · 外形复刻自 Reachy Mini，内核由闪猫科技独立实现 · 原创部分 CC BY-NC-SA 4.0（非商业）</sub>
</p>
