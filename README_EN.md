<p align="center">
  <a href="README.md">中文</a> | <b>English</b>
</p>

<p align="center">
  <img src="docs/images/hero.webp" alt="FlashReachMini by FlashCat" width="62%">
</p>

<p align="center">
  <sub>Product render · Reachy Mini-style exterior, completely new ESP32 firmware</sub>
</p>

<h1 align="center">FlashCat FlashReachMini</h1>

<p align="center">
  <b>Reachy Mini's iconic look, rebuilt on the Shanmao 1 board.</b><br>
  An ESP32-S3 desktop robot powered by Xiaozhi AI — 6-DOF Stewart head, single-eye display and 120 baked moves.
</p>

<p align="center">
  <img alt="MCU: ESP32-S3" src="https://img.shields.io/badge/MCU-ESP32--S3-1f6feb?style=flat-square">
  <img alt="ESP-IDF 5.5.x" src="https://img.shields.io/badge/ESP--IDF-5.5.x-black?style=flat-square">
  <img alt="6 servos" src="https://img.shields.io/badge/Servos-6%20Stewart-orange?style=flat-square">
  <img alt="AI: Xiaozhi" src="https://img.shields.io/badge/AI-Xiaozhi-2ea44f?style=flat-square">
  <img alt="License: CC BY-NC-SA 4.0" src="https://img.shields.io/badge/License-CC%20BY--NC--SA%204.0-ff69b4?style=flat-square">
  <img alt="Non-commercial" src="https://img.shields.io/badge/Personal%20%26%20Non--Commercial-important?style=flat-square">
  <img alt="FlashCat" src="https://img.shields.io/badge/FlashCat-%E9%97%AA%E7%8C%AB%E9%80%A0%E7%89%A9-ff6b35?style=flat-square">
</p>

<p align="center">
  <a href="#overview"><b>Overview</b></a> ·
  <a href="#features"><b>Features</b></a> ·
  <a href="#hardware"><b>Hardware</b></a> ·
  <a href="#web-console"><b>Web Console</b></a> ·
  <a href="#build--flash"><b>Build &amp; Flash</b></a> ·
  <a href="docs/使用说明.md"><b>User Guide (中文)</b></a> ·
  <a href="THIRD_PARTY_NOTICES.md"><b>Notices</b></a>
</p>

---

## Overview

**FlashReachMini (product name: ReachMini)** is a source-available, non-commercial desktop robot firmware by FlashCat Technology (闪猫科技 / 闪猫造物). It runs on the **Shanmao 1 all-in-one robot development board (ESP32-S3)** and drives **six FlashCat custom high-performance clutch 9 g servos** forming a Reachy Mini-style 6-DOF Stewart head platform. A 240×240 single-eye display gives it the Reachy face; a camera is optional.

The **exterior is a close copy of Pollen Robotics' Reachy Mini** — rounded head, two antennas, big/small eye face and egg-shaped body. We do not present it as merely "inspired by"; the look is reproduced from Reachy Mini. The **inside is entirely different**:

- It is **not** a port of the Reachy Mini SDK and does not run Reachy's Linux/Python/Rust stack;
- The MCU is an **ESP32-S3**, and the firmware is written in C++ on top of **Xiaozhi AI (xiaozhi-esp32)** and ESP-IDF;
- Reachy-style dances and kinematics are **pre-baked offline into lookup tables** — no runtime IK on the device;
- FlashCat adds a **1 Hz autonomous gesture engine, a built-in web console, motion recording + baking, per-servo calibration/trim, and optional camera support** for the Shanmao 1 hardware;
- Six **FlashCat custom clutch 9 g servos** replace the original drive scheme.

Put simply: **Reachy Mini's shell, FlashCat's soul.**

> **Not an official Reachy Mini project.** This is an independent project by FlashCat Technology and is not affiliated with, sponsored by, or endorsed by Pollen Robotics. "Reachy Mini" and related marks belong to their owners. `ReachMini` / `FlashReachMini` is FlashCat's name for its own hardware and firmware. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for attribution and licensing.
>
> **License notice:** original FlashCat work is licensed under **CC BY-NC-SA 4.0** — personal study, research and **non-commercial** use only; commercial use requires separate written permission from FlashCat / Shanmao Tech. Xiaozhi-derived code remains MIT; Reachy motion/kinematics data remains Apache-2.0. See [License & Credits](#license--credits).

### How it relates to Reachy Mini

| | Reachy Mini | FlashReachMini |
|---|---|---|
| Origin | Original robot by Pollen Robotics | ESP32 desktop robot by FlashCat |
| Exterior | Original design | **Reproduced from Reachy Mini**, not an original design |
| MCU | Official design | Shanmao 1 board (ESP32-S3) |
| Servos | Official design | 6 × FlashCat custom clutch 9 g servos |
| Software | Reachy Mini SDK | Xiaozhi AI + ESP-IDF, independent C++ firmware |
| Motion | Official motion libraries | Ported and pre-baked into `int16` lookup tables |
| Interaction | Official app / SDK | Voice, MCP tools, built-in web console |

## Features

### Voice powered by Xiaozhi AI

- Wake word: **"你好小智"** (Ni Hao Xiao Zhi); natural voice conversation and interruption;
- WebSocket and MQTT+UDP transports;
- Works with [xiaozhi.me](https://xiaozhi.me) or a self-hosted xiaozhi-esp32-server;
- The LLM can control motion, servos and the optional camera through MCP tools.

### 6-DOF Stewart head, 120 baked moves

- Closed-form inverse kinematics for a Reachy Mini-style Stewart platform, computed offline;
- **120 baked moves**: 20 original Reachy Mini preset dances + 100 FlashCat extensions (nodding, looking around, shyness, hiding, spinning, dancing, bouncing, emotions...);
- Adjustable cycles (1–10) and BPM (60–180);
- Direct servo control, per-servo trim and zero-pose calibration saved in NVS;
- Servo slew rate limited to 700 °/s.

### Reachy-style single-eye display

- 240×240 single-eye UI: white sclera, blue iris, black pupil, upper/lower eyelids;
- Gaze movement, random blinking and three status dots;
- State-aware: standby / connecting / listening / speaking / idle;
- The single active eye plus the big/small eye face recreates the Reachy Mini expression.

### Autonomous gesture engine

- 1 Hz state + emotion polling inserts short gestures while idle, listening or speaking;
- Sparse while idle and restrained while speaking;
- Toggle with `self.otto.set_auto_gesture`.

### Built-in web console

Open `http://<device-ip>:8080/` on the same Wi-Fi — no app required:

- Choose from 120 preset moves, cycles and BPM;
- Direct s1..s6 servo control and transition time;
- Read/save per-servo trims;
- Calibrate the head zero pose;
- Record keyframes → preview → export JSON → bake into the firmware;
- Live logs and status polling.

### MCP tools

`self.otto.dance`, `list_dances`, `play_user_move`, `list_user_moves`, `set_auto_gesture`, `set_reachy_zero`, `set_trim`, `get_trims`, `servo_sequences`, `action` (`home`), `stop`, `get_status`, `get_ip`, `self.battery.get_level`, and `self.camera.take_photo` (optional camera).

Example JSON-RPC:

```json
{"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"self.otto.dance","arguments":{"move":"simple_nod","cycles":2,"bpm":114}}}
```

### Optional camera

- Auto-detects OV2640 / OV3660 / GC2145;
- VGA 640×480 capture, aspect-preserving preview and same-frame photo upload;
- `self.camera.take_photo`; disabled automatically when no camera is present.

### Made for Shanmao 1

- Shanmao 1 all-in-one robot development board (ESP32-S3, 16 MB flash, Octal PSRAM);
- Adapted from the Shanmao 1 Otto camera board's six servo channels, I²S audio, 240×240 LCD and camera bus;
- Keeps board ID `otto-robot` and project name `xiaozhi` for hardware abstraction and flashing compatibility.

## Product gallery

<table>
  <tr>
    <td align="center" width="33%"><img src="docs/images/front.webp" alt="Front"><br><sub>Front · big + small eye</sub></td>
    <td align="center" width="33%"><img src="docs/images/three-quarter.webp" alt="Three-quarter"><br><sub>Front three-quarter</sub></td>
    <td align="center" width="33%"><img src="docs/images/side.webp" alt="Side"><br><sub>Side</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/back.webp" alt="Back"><br><sub>Back · speaker opening</sub></td>
    <td align="center"><img src="docs/images/rear-quarter.webp" alt="Rear three-quarter"><br><sub>Rear three-quarter</sub></td>
    <td align="center"><img src="docs/images/rear.webp" alt="Other side"><br><sub>Other side</sub></td>
  </tr>
  <tr>
    <td align="center" colspan="3"><img src="docs/images/real-photo.webp" alt="Real unit" width="220"><br><sub>Real unit (photo from FlashCat website)</sub></td>
  </tr>
</table>

> Renders and photo courtesy of FlashCat Technology. Exterior reproduced from Reachy Mini; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Hardware

| Item | Specification |
|---|---|
| MCU | ESP32-S3 (Shanmao 1 board, 16 MB flash, Octal PSRAM) |
| Servos | 6 × FlashCat custom high-performance clutch 9 g servos (Stewart joints s1..s6, 50 Hz PWM) |
| Display | 240×240 SPI LCD (ST7789), Reachy-style single-eye UI |
| Audio | Full-duplex I²S, microphone + speaker, 16 kHz |
| Wireless | Wi-Fi 2.4 GHz + BLE 5 |
| Camera | Optional: OV2640 / OV3660 / GC2145 auto-detect, VGA capture |
| Button | BOOT (GPIO0): provisioning / wake / interrupt |
| Power | Li-ion battery + USB (board-revision dependent, battery level readable) |

See [docs/硬件与引脚.md](docs/硬件与引脚.md) for GPIO mapping, servo order and safety limits (Chinese). This repository does **not** include Reachy Mini hardware design files or CAD.

## Web Console

Open `http://<device-ip>:8080/` from the same Wi-Fi. The device IP is shown in the serial log or via `self.otto.get_ip`. The console also exposes JSON-RPC 2.0 at `ws://<device-ip>:8080/ws`.

> The console has **no authentication** — use it only on a trusted LAN and never expose it to the public internet.

## Build & Flash

Requirements: **ESP-IDF 5.5.x** (verified with v5.5.5), Python 3.9+, CMake, Ninja and a data-capable USB-C cable. First build downloads Component Manager dependencies.

```bash
git clone https://github.com/FlashCat-Jordan/FlashReachMini.git
cd FlashReachMini

source ~/esp/esp-idf/export.sh   # this machine uses ESP-IDF v5.5.5; use your own 5.5.x path
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/cu.usbmodemXXXX flash monitor
```

Defaults: single board `BOARD_TYPE_OTTO_ROBOT` (only `otto-robot` is kept), ESP32-S3, 16 MB flash, `partitions/v2/16m.csv`, Simplified Chinese, AFE wake word "你好小智" (`CONFIG_USE_AFE_WAKE_WORD=y`, `CONFIG_SR_WN_WN9_NIHAOXIAOZHI_TTS=y`), project `xiaozhi` v2.2.6.

> The app partition is ~2% free (~90 KB) in the verified build. Check `idf.py size` before adding tables or new features.

Full-image flash (overwrites NVS, Wi-Fi and calibration):

```bash
idf.py merge-bin
python -m esptool --chip esp32s3 -p /dev/cu.usbmodemXXXX -b 460800 \
  write_flash 0x0 build/merged-binary.bin
```

> `idf.py flash` already flashes bootloader, partition table, app and assets according to `build/flash_args`; prefer it unless you need a merged image.

### First boot

1. Wait ~10 s; the device enters provisioning mode.
2. Join hotspot `Xiaozhi-XXXX` (no password), open `192.168.4.1`, configure 2.4 GHz Wi-Fi.
3. The device speaks the activation prompt and reads the 6-digit code digit by digit; the code is also in the serial log. Activate at <https://xiaozhi.me>.
4. Say **"你好小智"** to wake it.
5. Open `http://<device-ip>:8080/` and **calibrate the zero pose first**.

> Calibrate before playing any dance, otherwise baked motions will be tilted. See the Chinese [User Guide](docs/使用说明.md#第一次使用先标定零位) for the full walkthrough.

## Development

```text
main/
├── application.cc / mcp_server.cc  # Xiaozhi app + MCP server
├── audio/ display/ protocols/      # Shared Xiaozhi subsystems
└── boards/
    ├── common/                     # Shared board helpers
    └── otto-robot/                 # FlashReachMini board
        ├── config.h                # Pins + REACHY_STEWART_CONFIG
        ├── otto_controller.cc      # Action queue, MCP tools, gesture engine
        ├── reachy_player.cc/.h     # Lookup-table playback
        ├── reachy_eye.cc/.h        # Single-eye LVGL UI
        ├── reachy_dances_data.h    # 120 baked moves (generated)
        ├── reachy_user_moves_data.h # User-recorded moves (generated)
        ├── servo_channel.cc/.h     # Per-servo PWM / trim / rate limit
        ├── servo_platform.cc/.h    # 6-channel MoveTo / Oscillate
        └── websocket_control_server.cc  # Built-in web console
partitions/v2/16m.csv               # 16 MB partition table
tools/reachy_bake/                  # Offline motion/keyframe bakers
docs/                               # User guide, hardware/pinout, product images
```

- **Motions**: edit `tools/reachy_bake/reachy_dances.*` (or add keyframe JSON) and re-bake — see [tools/reachy_bake/README.md](tools/reachy_bake/README.md).
- **Pins / servos**: edit `main/boards/otto-robot/config.h` (`CAMERA_VERSION_CONFIG`, `REACHY_STEWART_CONFIG`).
- **Web console / MCP**: `websocket_control_server.cc`, `otto_controller.cc`, `main/mcp_server.cc`.
- **AI assistant rules**: [AGENTS.md](AGENTS.md).

## License & Credits

FlashReachMini uses **layered licensing** (see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)):

- **Original FlashCat / Shanmao Tech work** (Reachy-style motion integration and adaptation, servo channel/platform, single-eye UI, web console, motion recording, docs and images): **CC BY-NC-SA 4.0** — attribution, **non-commercial use only**, share-alike. Free for personal study and research; **commercial use requires separate written permission from FlashCat / Shanmao Tech**. See [LICENSE](LICENSE).
- **Xiaozhi AI / xiaozhi-esp32** (MIT): voice, protocol, MCP, display and audio foundations — <https://github.com/78/xiaozhi-esp32>. Original copyright and MIT text: [licenses/MIT-xiaozhi-esp32.txt](licenses/MIT-xiaozhi-esp32.txt).
- **Shanmao 1 Otto camera / shanmao1-otto** (MIT): board, camera, display/audio and servo hardware foundation — <https://github.com/FlashCat-Jordan/shanmao1-otto>.
- **Reachy Mini** by Pollen Robotics — **exterior source**: <https://github.com/pollen-robotics/reachy_mini>
  - The exterior is a reproduction; this project is not affiliated with or endorsed by Pollen Robotics. "REACHY" is a US registered trademark of Pollen Robotics (Reg. No. 7511065).
  - Reachy Mini hardware design files are licensed **CC BY-SA-NC**; this repo does not include them.
  - Motion/kinematics sources under **Apache-2.0**: [reachy_mini_dances_library](https://github.com/pollen-robotics/reachy_mini_dances_library) and [reachy_mini_rust_kinematics](https://github.com/pollen-robotics/reachy_mini_rust_kinematics). Ported code and derived tables remain subject to Apache-2.0 — see [licenses/Apache-2.0.txt](licenses/Apache-2.0.txt).
- **Servo layer**: `main/boards/otto-robot/servo_channel.*` and `servo_platform.*` are original FlashCat implementations licensed under CC BY-NC-SA 4.0; this repo contains no GPL servo code.
- **Other**: Font Awesome glyphs (CC BY 4.0 / OFL 1.1), gifdec (public domain), selected scripts (Apache-2.0), etc. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the full notices, trademark/non-affiliation disclaimers and image credits. Issues and PRs correcting missing attribution are welcome.

## Links

- FlashCat Technology: <https://shanmaotech.cn/>
- Flashduck: <https://github.com/FlashCat-Jordan/Flashduck>
- Shanmao 1 Otto camera: <https://github.com/FlashCat-Jordan/shanmao1-otto>
- Xiaozhi AI: <https://github.com/78/xiaozhi-esp32>
- Reachy Mini: <https://github.com/pollen-robotics/reachy_mini>
- Chinese user guide: [docs/使用说明.md](docs/使用说明.md)
- Hardware & pinout: [docs/硬件与引脚.md](docs/硬件与引脚.md)
- Baker tools: [tools/reachy_bake/README.md](tools/reachy_bake/README.md)

---

<p align="center">
  <sub>闪猫造物 · FlashReachMini · Exterior reproduced from Reachy Mini; firmware independently built by FlashCat Technology · Original work CC BY-NC-SA 4.0 (non-commercial)</sub>
</p>
