# reach-mini 板级 — 闪猫1号 / FlashReachMini

这是 FlashReachMini 使用的 ESP32-S3 板级，运行在**闪猫1号全能机器人开发板**上，驱动 Reachy Mini 外形的 6 自由度 Stewart 头部平台：

- 6 个舵机按顺序对应 Stewart 并联平台的 6 个关节 `s1..s6`；
- 动作由 `ReachyPlayer` 播放**离线烘焙的查找表**，固件运行时不做 IK；
- 正面是一块 240×240 的 Reachy 风格单眼屏；
- 具备语音对话、MCP 工具、配网、可选摄像头与内置网页控制台能力。

> 外形复刻自 Reachy Mini（Pollen Robotics），本项目与 Pollen Robotics 无关联；详见根目录 [THIRD_PARTY_NOTICES.md](../../../THIRD_PARTY_NOTICES.md)。

## 关键文件

| 文件 | 作用 |
|---|---|
| `config.h` | 引脚（`s1_pin..s6_pin`）、摄像头/屏幕/音频参数、`REACHY_STEWART_CONFIG` |
| `config.json` | 构建变体 `reach-mini`，target `esp32s3` |
| `reach_mini_board.cc` | 板卡初始化：屏幕、按键、音频、摄像头、电源、WebSocket 控制台 |
| `motion_controller.cc` | 动作队列、MCP 工具、标定、自主手势引擎 |
| `reachy_player.cc/.h` | 烘焙表播放；零位/trim 读取；播放用户动作 |
| `reachy_eye.cc/.h` | 单眼 LVGL 绘制：巩膜、虹膜、瞳孔、眨眼、视线、状态点 |
| `reachy_dances_data.h` | 120 个烘焙动作（自动生成） |
| `reachy_user_moves_data.h` | 用户录制动作（自动生成） |
| `reach_mini_display.cc/.h` | 显示封装、情绪码映射（供手势引擎使用） |
| `status_icon_font.c` | 状态栏字体图标（Font Awesome 子集） |
| `servo_channel.cc/.h` | 单路舵机 PWM、trim、限幅与限速（闪猫原创实现） |
| `servo_platform.cc/.h` | 6 路平台：挂载、trim、MoveTo 余弦缓动、Oscillate 振荡（闪猫原创实现） |
| `websocket_control_server.cc/.h` | 内嵌网页控制台 + WebSocket JSON-RPC |
| `power_manager.h` | 电量读取/低电处理 |

## 舵机映射与标定

- `s1..s6` 对应 `ServoPlatform::Init` 传入的 6 个引脚，默认顺序见 [docs/硬件与引脚.md](../../../docs/硬件与引脚.md)；
- `REACHY_STEWART_CONFIG` 定义：
  - `servo_index[6]`：Stewart 关节 → 舵机下标；
  - `gain[6]`：弧度到舵机角度的增益/方向（默认 `+180/π`）；
  - `default_center_deg[6]`：默认零位（默认 90°）。
- 运行时零位优先读 NVS（`reachy_zero` 命名空间）；用 `self.reachmini.set_zero` 或控制台「标定零位」保存当前读数。
- 微调保存在 NVS `servo_trims` 命名空间（-50～50°），可通过 `self.reachmini.set_trim` / 控制台修改。
- 播放公式：`servo_deg = center_deg + gain * (delta_mrad / 1000.0) + trim`，再按 `0–180°` 限幅与限速输出。
- 用户录制动作使用**绝对角度**，直接按 0–180° 下发（仍会叠 trim/限速）。

> 上电后先标定零位再播放动作；动作会撞结构、舵机方向不对时立即停止并断电检查。

## MCP 工具

板级注册的工具（详见 `motion_controller.cc` 的 `RegisterMcpTools()`）：

- `self.reachmini.dance` — 播放预设动作（`move`、`cycles` 1–10、`bpm` 60–180）；
- `self.reachmini.list_dances` — 列出全部 120 个动作名；
- `self.reachmini.play_user_move` / `self.reachmini.list_user_moves` — 播放/列出用户录制动作；
- `self.reachmini.set_zero` — 标定头部零位；
- `self.reachmini.set_trim` / `self.reachmini.get_trims` — 6 路舵机微调；
- `self.reachmini.set_auto_gesture` — 开关自主手势引擎；
- `self.reachmini.servo_sequences` — 自定义舵机序列（`s1..s6`，0–180°）；
- `self.reachmini.action` — 基础动作（当前支持 `home`）；
- `self.reachmini.stop` / `self.reachmini.get_status` / `self.reachmini.get_ip`；
- `self.battery.get_level`；
- 通用工具（`self.camera.take_photo` 等）注册在 `main/mcp_server.cc`。

## 网页控制台

`WebSocketControlServer` 在设备联网后监听 `:8080`：

- `GET /`：内嵌控制台 HTML（无外网依赖）；
- `WS /ws`：JSON-RPC 2.0，与 MCP 工具调用相同；
- MCP 响应会同时广播给控制台客户端。

控制台提供预设舞蹈、舵机直控、微调、零位标定、动作录制与日志。**无鉴权，仅用于可信局域网。**

## 自主手势引擎

`MotionController` 内用 1 Hz `esp_timer`：

- 读取 `Application::GetDeviceState()` 与情绪码（`GetEmotionCode()`，由 `SetEmotion` 映射 happy/sad/angry/surprised/thinking/shy 等）；
- 在待机/聆听/说话状态挑选动作组，带冷却与随机抖动；
- 仅入队，不直接驱动舵机；正在播动作或队列非空时跳过；
- 可用 `self.reachmini.set_auto_gesture` 关闭。

## 构建与烧录

```bash
source ~/esp/esp-idf/export.sh   # 本机 v5.5.5；换成你的 5.5.x 路径
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/cu.usbmodemXXXX flash monitor
```

- 需要 **ESP-IDF 5.5.x**（v5.5.5 验证）；不要使用 6.0.1。
- 只构建 `reach-mini` 板级（`main/Kconfig.projbuild` 与 `main/CMakeLists.txt` 已固定）。
- 动作数据修改后，先按 [tools/reachy_bake/README.md](../../../tools/reachy_bake/README.md) 重新烘焙，再编译。

## 安全与许可

- 舵机限速 700 °/s（`SERVO_LIMIT_DEFAULT`），不要随意取消；标定前确保头部周围无障碍。
- 许可采用分层：闪猫原创部分（含 `servo_channel.*` / `servo_platform.*`、Reachy 集成、UI、控制台等）为 **CC BY-NC-SA 4.0（非商业）**；继承自上游的语音框架与硬件适配代码保留 MIT，Reachy 动作/运动学代码与烘焙数据保留 Apache-2.0。详见 [THIRD_PARTY_NOTICES.md](../../../THIRD_PARTY_NOTICES.md) 与 [LICENSE](../../../LICENSE)。
- 本仓库不含 GPL 来源的舵机代码。
- 动作/运动学数据来自 Apache-2.0 的 Reachy Mini 开源项目，详见 [THIRD_PARTY_NOTICES.md](../../../THIRD_PARTY_NOTICES.md) 与 [licenses/Apache-2.0.txt](../../../licenses/Apache-2.0.txt)。
- app 分区余量约 2%（约 90 KB），加表/加功能前先 `idf.py size`。
