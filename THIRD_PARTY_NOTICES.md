# 许可范围、第三方组件与致谢 / License Scope & Third-Party Notices

FlashReachMini 由闪猫科技（Shanmao Tech / 闪猫造物）发布。仓库采用**分层许可**，不同来源的代码/数据保留各自许可；请以本文件与 [licenses/](licenses/) 为准。

| 范围 | 许可 | 说明 |
|---|---|---|
| 闪猫科技原创部分（Reachy 风格动作集成与适配、舵机通道/平台 `servo_channel.*` / `servo_platform.*`、单眼 UI、网页控制台、用户动作录制、文档与图片等） | **CC BY-NC-SA 4.0** | 署名、**非商业性使用**、相同方式共享；个人学习与研究自由使用，**商业使用需另行获得闪猫科技书面授权**。全文见 [LICENSE](LICENSE) / [licenses/CC-BY-NC-SA-4.0.txt](licenses/CC-BY-NC-SA-4.0.txt)。 |
| 继承自小智 AI / xiaozhi-esp32 的代码 | **MIT** | 保留原版权声明，全文见 [licenses/MIT-xiaozhi-esp32.txt](licenses/MIT-xiaozhi-esp32.txt)。 |
| 移植/衍生自 Reachy Mini 运动学与舞蹈库的代码、烘焙数据 | **Apache-2.0** | 保留署名与许可，全文见 [licenses/Apache-2.0.txt](licenses/Apache-2.0.txt)。 |
| 其他第三方（Font Awesome 图标、gifdec、部分脚本等） | 见下文 | 仅占少数文件。 |

> 本仓库**不包含** GPL 来源的舵机驱动代码：原 Otto/Obijuan 派生的 PWM 与 6 路平台底层已被替换为闪猫独立实现的 `servo_channel.*` / `servo_platform.*`。原项目中的双足步态与其余 Otto 专用代码已移除。

## 1. 小智 AI / xiaozhi-esp32（MIT）

- 仓库：<https://github.com/78/xiaozhi-esp32>
- 许可：MIT
- 版权：
  - Copyright (c) 2025 Shenzhen Xinzhi Future Technology Co., Ltd.
  - Copyright (c) 2025 Project Contributors
- 使用方式：语音交互、通信协议、MCP、显示与音频等基础能力来自 xiaozhi-esp32；本仓库在基础上做了闪猫1号/Reachy 适配与修改。原 MIT 许可全文见 [licenses/MIT-xiaozhi-esp32.txt](licenses/MIT-xiaozhi-esp32.txt)。

## 2. 闪猫1号 Otto 摄像头版 / shanmao1-otto（MIT）

- 仓库：<https://github.com/FlashCat-Jordan/shanmao1-otto>
- 许可：MIT
- 使用方式：板级引脚、摄像头检测、屏幕/音频/电源初始化与 6 路舵机硬件适配基于闪猫科技此前的公开固件；FlashReachMini 沿用板级 ID `otto-robot`。涉及文件包括 `main/boards/otto-robot/otto_robot.cc`、`otto_controller.cc`、`otto_emoji_display.*`、`power_manager.h` 等（后续有闪猫的 Reachy 改造）。

## 3. Reachy Mini —— 外形来源、商标与数据（Apache-2.0）

### 外形与非官方声明

- FlashReachMini 的**外形**（头部与身体的轮廓、两根天线、大小眼造型、蛋形身体）**复刻自 Pollen Robotics 的 Reachy Mini**，不是闪猫的原创设计，也不只是“灵感来源”。
- **本项目是闪猫科技的独立项目，与 Pollen Robotics 没有关联，未获得其授权、合作或背书。**“Reachy Mini”是 Pollen Robotics 的产品名称；“REACHY”是其在美国注册的商标（Reg. No. 7511065）。本项目不使用其 Logo，也不以官方名义宣传。
- Reachy Mini 的[硬件设计文件采用 CC BY-SA-NC 许可](https://github.com/pollen-robotics/reachy_mini#license)。**本仓库不包含 Reachy Mini 的 CAD、STL/STEP 或硬件设计文件**；仓库中的图片是闪猫科技提供的产品截图/渲染与实物照片。若你基于相同外形制作、发布或销售外壳/套件，请自行确认并遵守 CC BY-SA-NC 及适用的商标、外观设计等要求（本文件不构成法律意见）。

### 动作与运动学数据

| 上游项目 | 地址 | 许可 | 在本项目中的使用 |
|---|---|---|---|
| Reachy Mini SDK | <https://github.com/pollen-robotics/reachy_mini> | Apache-2.0 | 外形来源；`kinematics_data.json` 参考 |
| Reachy Mini Dances Library | <https://github.com/pollen-robotics/reachy_mini_dances_library> | Apache-2.0 | 动作原语与 20 个预设舞移植至 `tools/reachy_bake/reachy_dances.*`，并经 `bake.cc` 烘焙进 `reachy_dances_data.h`；闪猫另扩展 100 个动作 |
| Reachy Mini Rust Kinematics | <https://github.com/pollen-robotics/reachy_mini_rust_kinematics> | Apache-2.0 | 闭式逆运动学移植至 `tools/reachy_bake/reachy_kinematics.*` |

- 版权归 Pollen Robotics 及其贡献者所有。
- 修改说明（Apache-2.0 §4(b)）：`reachy_dances.*` 由 Python 移植为 C++，去掉本机不存在的天线轴，并扩展到 120 个动作；`reachy_kinematics.*` 由 Rust 移植为 C++；`reachy_dances_data.h` 为 IK 离线计算结果（`int16` 毫弧度关节增量）；以上文件与上游衍生部分继续按 Apache-2.0 分发。
- 上述项目的仓库均未提供 `NOTICE` 文件。Apache-2.0 全文见 [licenses/Apache-2.0.txt](licenses/Apache-2.0.txt)。

## 4. 其他第三方

- **Font Awesome**：`main/boards/otto-robot/otto_icon_font.c` 由 `fontawesome-webfont.ttf` 生成（图标为 CC BY 4.0，字体为 SIL OFL 1.1，代码为 MIT）。见 <https://fontawesome.com/license/free>。
- **gifdec**：`main/display/lvgl_display/gif/` 为公有领域（public domain），见 [main/display/lvgl_display/gif/LICENSE.txt](main/display/lvgl_display/gif/LICENSE.txt)。
- **构建脚本**：`scripts/build_default_assets.py`、`scripts/spiffs_assets/spiffs_assets_gen.py` 含 Espressif 的 SPDX Apache-2.0 声明（Copyright (c) 2024-2025 Espressif Systems (Shanghai) CO LTD），相关输出文件保留其声明。
- **ESP-IDF / Component Manager 依赖**（LVGL、ESP-SR、esp32-camera、esp_emote_gfx 等）不在本仓库内分发，构建时按各自许可获取；使用与再分发时请遵守各组件的许可。
- **闪猫1号硬件与产品资料**：由闪猫科技提供。

## 5. 图片

`docs/images/` 中的产品渲染/截图与实物照片由闪猫科技提供（截图为 Jordan 制作）；其中实物照片来自闪猫官网。外形来源与许可见上节；渲染图仅用于展示产品外形。

## 6. 联系方式与勘误

如发现署名或许可信息有遗漏、或你是相关权利人并希望补充/更正署名，请在本仓库提 Issue，或通过 [闪猫科技官网](https://shanmaotech.cn/) 联系我们。

---

*最后更新：2026-12-21*
