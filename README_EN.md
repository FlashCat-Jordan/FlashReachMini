<p align="center">
  <a href="README.md">中文</a> | <b>English</b>
</p>

<p align="center">
  <img src="docs/images/hero.webp" alt="FlashCat FlashReachMini" width="56%">
</p>

<h1 align="center">FlashCat FlashReachMini</h1>

<p align="center">
  <b>Reachy Mini-style exterior, rebuilt on FlashCat's ESP32-S3 core.</b><br>
  A desktop robot that listens, sees, and expresses itself through a single-eye display and 120 baked head moves.
</p>

<p align="center">
  <img alt="MCU: ESP32-S3" src="https://img.shields.io/badge/MCU-ESP32--S3-1f6feb?style=flat-square">
  <img alt="ESP-IDF 5.5.x" src="https://img.shields.io/badge/ESP--IDF-5.5.x-black?style=flat-square">
  <img alt="6-DOF Stewart" src="https://img.shields.io/badge/Servos-6--DOF%20Stewart-orange?style=flat-square">
  <img alt="120 Baked Moves" src="https://img.shields.io/badge/Moves-120%20Baked-2ea44f?style=flat-square">
  <img alt="License: CC BY-NC-SA 4.0" src="https://img.shields.io/badge/License-CC%20BY--NC--SA%204.0-ff69b4?style=flat-square">
</p>

<p align="center">
  <a href="#overview"><b>Overview</b></a> ·
  <a href="#features"><b>Features</b></a> ·
  <a href="#gallery"><b>Gallery</b></a> ·
  <a href="#hardware"><b>Hardware</b></a> ·
  <a href="#build--flash"><b>Build &amp; Flash</b></a> ·
  <a href="#development"><b>Development</b></a> ·
  <a href="docs/使用说明.md"><b>User Guide (中文)</b></a> ·
  <a href="#license--credits"><b>License &amp; Credits</b></a>
</p>

---

## Overview

**FlashReachMini (product name: ReachMini)** is a source-available desktop robot firmware by FlashCat Technology (闪猫科技 / 闪猫造物). Built for the **Shanmao 1 all-in-one robot development board (ESP32-S3)** and **six FlashCat custom high-performance clutch 9 g servos**, it forms a 6-DOF Stewart parallel head platform paired with a 240×240 single-eye display and an optional camera.

While its **exterior is reproduced from Pollen Robotics' Reachy Mini** (rounded head, dual antennas, big/small eye face, and egg-shaped body), the internal architecture is rebuilt from scratch for a single microcontroller:

- **Pure C++ ESP-IDF firmware**: runs directly on ESP32-S3 with no Linux, Python, or Rust runtime stack;
- **Pre-baked offline kinematics**: closed-form 6-DOF Stewart inverse kinematics are computed offline and stored as `int16` milliradian lookup tables, enabling 120 fluid moves with zero runtime IK overhead;
- **Desktop companion capabilities**: adds a 1 Hz autonomous gesture engine, a Reachy-style LVGL single-eye UI, a built-in LAN web console, keyframe motion recording/baking, and per-servo calibration/trims.

> **Disclaimer:** This is an independent project by FlashCat Technology and is not affiliated with, sponsored by, or endorsed by Pollen Robotics. "REACHY" is a registered trademark of Pollen Robotics. This repository contains firmware source and product imagery only — **no Reachy Mini hardware design or CAD files are included**. Original FlashCat work is licensed under **CC BY-NC-SA 4.0 (personal & non-commercial use only)**; upstream open-source components retain their original licenses. See [License & Credits](#license--credits) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Features

### 🎙️ Voice Interaction & Vision

- **Wake word & full-duplex voice**: offline wake-word detection, natural conversation, and interruption over WebSocket or MQTT+UDP — connect to compatible cloud services or your own self-hosted AI backend;
- **MCP tool integration**: exposes robot motions, servo control, battery status, and photo capture to LLMs via device-side MCP tools;
- **Optional camera**: auto-detects **OV2640 / OV3660 / GC2145** sensors with VGA 640×480 aspect-preserving preview and capture (automatically disabled if no camera is attached).

### 🕺 6-DOF Stewart Head & 120 Baked Moves

- **120 baked moves**: 20 original Reachy Mini preset dances + 100 FlashCat extensions (nodding, looking around, shyness, hiding, spinning, dancing, bouncing, and expressive emotions);
- **Adjustable playback**: configurable repeat cycles (1–10) and tempo (60–180 BPM);
- **Calibration & safety**: NVS-persisted zero-pose calibration, per-servo trims (`-50°` to `50°`), and a `700 °/s` slew-rate limit.

### 👁️ Single-Eye Display & Autonomous Gesture Engine

- **240×240 single-eye UI**: LVGL renders white sclera, blue iris, black pupil, upper/lower eyelids, gaze tracking, random blinking, and three status dots across standby, connecting, listening, speaking, and idle states;
- **Autonomous gesture engine**: polls state and emotion at 1 Hz to sprinkle subtle short gestures while idle, listening, or speaking without interrupting speech; can be toggled anytime.

### 🎛️ Built-in Web Console

Once connected to Wi-Fi, open `http://<device-ip>:8080/` from any browser on the same network (also exposes JSON-RPC 2.0 at `ws://<device-ip>:8080/ws`):

- **Preset dances**: browse all 120 moves with Chinese labels, set cycles/BPM, or emergency-stop back to home;
- **Direct servo & trim control**: adjust `s1..s6` (`0–180°`, `90°` neutral), tune transition time, save per-servo trims, and **calibrate the zero pose**;
- **Keyframe recording**: pose frame by frame, preview live on the robot, and export JSON for offline baking;
- **Live status & logs**: polls `moving / idle` state and displays JSON-RPC traffic.

> The web console has **no authentication** — use it only on a trusted LAN and never expose it to the public internet. See the Chinese [User Guide](docs/使用说明.md) for details.

## Gallery

<table>
  <tr>
    <td align="center" width="33%"><img src="docs/images/front.webp" alt="Front view"><br><sub>Front · big &amp; small eyes</sub></td>
    <td align="center" width="33%"><img src="docs/images/three-quarter.webp" alt="Front three-quarter view"><br><sub>Front 3/4 view</sub></td>
    <td align="center" width="33%"><img src="docs/images/side.webp" alt="Right three-quarter view"><br><sub>Right 3/4 view</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/back.webp" alt="Rear view"><br><sub>Rear · speaker grille</sub></td>
    <td align="center"><img src="docs/images/rear-quarter.webp" alt="Rear three-quarter view"><br><sub>Rear 3/4 view</sub></td>
    <td align="center"><img src="docs/images/rear.webp" alt="Back render"><br><sub>Back render</sub></td>
  </tr>
  <tr>
    <td align="center" colspan="3"><img src="docs/images/real-photo.webp" alt="Physical unit" width="240"><br><sub>Physical unit</sub></td>
  </tr>
</table>

> Renders and photo provided by FlashCat Technology. Exterior reproduced from Reachy Mini; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Hardware

| Component | Specification |
|---|---|
| MCU | ESP32-S3 (Shanmao 1 board, 16 MB flash, Octal PSRAM) |
| Servos | 6 × FlashCat custom high-performance clutch 9 g servos (Stewart `s1..s6`, 50 Hz PWM) |
| Display | 240×240 SPI LCD (ST7789), single-eye UI |
| Audio | Full-duplex I²S mic + speaker, 16 kHz |
| Wireless | Wi-Fi 2.4 GHz + BLE 5 |
| Camera | Optional: OV2640 / OV3660 / GC2145 auto-detect, VGA 640×480 |
| Button | BOOT (GPIO0): provisioning / wake / interrupt |
| Power | Li-ion battery + USB (battery voltage monitoring supported) |

- See [docs/硬件与引脚.md](docs/硬件与引脚.md) (Chinese) for GPIO pinouts, servo ordering, and safety limits.
- Servo headers follow the Shanmao 1 all-in-one robot board silkscreen and map sequentially to Stewart joints `s1..s6` (configurable in `main/boards/reach-mini/config.h`).
- This repository does **not** include Reachy Mini hardware design files or CAD/3D models.

## Build & Flash

### Requirements

- **ESP-IDF 5.5.x** (verified on v5.5.5; ESP-IDF 6.0.x is not supported)
- Python 3.9+, CMake, Ninja
- Data-capable USB-C cable (first build requires internet access for Component Manager)

### Build & Flash

```bash
git clone https://github.com/FlashCat-Jordan/FlashReachMini.git
cd FlashReachMini

source ~/esp/esp-idf/export.sh   # replace with your ESP-IDF 5.5.x path
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/cu.usbmodemXXXX flash monitor
```

<details>
<summary>Default build configuration &amp; merged-binary flashing</summary>

- Board target: `CONFIG_BOARD_TYPE_REACH_MINI` (only `reach-mini` is retained in this repository)
- Partition table: `partitions/v2/16m.csv` (16 MB flash: 3.9 MB app + 8 MB assets)
- Language / wake word defaults: Simplified Chinese, wake word **"你好小智"** (customizable via `idf.py menuconfig`)
- `idf.py flash` flashes bootloader, partition table, app, and assets automatically via `build/flash_args`. To create and flash a single merged image instead:

  ```bash
  idf.py merge-bin
  python -m esptool --chip esp32s3 -p /dev/cu.usbmodemXXXX -b 460800 \
    write_flash 0x0 build/merged-binary.bin
  ```

  > Note: flashing a merged image overwrites NVS and clears saved Wi-Fi credentials and servo calibration.

</details>

### First Boot

1. Wait ~10 s for provisioning mode, join the device hotspot (`Xiaozhi-XXXX`, open), and visit `192.168.4.1` to configure 2.4 GHz Wi-Fi.
2. Follow the spoken or serial-log activation prompt; the default wake word is **"你好小智"** (or point the firmware at your own compatible backend).
3. Open `http://<device-ip>:8080/` on the same Wi-Fi and **calibrate the zero pose first** before testing small moves and dances.

## Development

### Repository Layout

```text
FlashReachMini/
├── main/
│   ├── application.cc                 # Main state machine, voice pipeline & provisioning
│   ├── mcp_server.cc                  # Device-side MCP server & shared tools
│   ├── audio/ display/ protocols/     # Audio chain, LVGL display base, WebSocket/MQTT
│   └── boards/
│       ├── common/                    # Shared board drivers (Wi-Fi, camera, power)
│       └── reach-mini/                # FlashReachMini board implementation
│           ├── config.h               # Pinout & REACHY_STEWART_CONFIG
│           ├── reach_mini_board.cc    # Board init: LCD, audio, camera, web console
│           ├── motion_controller.cc   # Action queue, MCP tools, auto-gesture engine
│           ├── reach_mini_display.cc/.h # Single-eye display wrapper & emotion mapping
│           ├── status_icon_font.c     # Status bar icon font
│           ├── reachy_player.cc/.h    # Baked lookup-table player
│           ├── reachy_eye.cc/.h       # Single-eye LVGL UI
│           ├── reachy_dances_data.h   # 120 baked moves (generated)
│           ├── reachy_user_moves_data.h # User-recorded moves (generated)
│           ├── servo_channel.cc/.h    # FlashCat PWM / trim / slew-rate driver
│           ├── servo_platform.cc/.h   # 6-channel MoveTo / Oscillate platform
│           └── websocket_control_server.cc # Built-in web console (:8080)
├── partitions/v2/16m.csv              # 16 MB partition table
├── tools/reachy_bake/                 # Offline motion & keyframe bakers
├── docs/                              # User guide, hardware pinout, images
└── THIRD_PARTY_NOTICES.md             # Third-party attributions & licenses
```

### Customization

- **Motions**: edit `tools/reachy_bake/reachy_dances.*` or record keyframes in the web console and run the baker per [tools/reachy_bake/README.md](tools/reachy_bake/README.md). Verified builds leave ~2% (~90 KB) free in the app partition — check `idf.py size` before adding large tables.
- **Pins & servo mapping**: edit `CAMERA_VERSION_CONFIG` and `REACHY_STEWART_CONFIG` in `main/boards/reach-mini/config.h`.
- **Web console & MCP tools**: see `websocket_control_server.cc` and `motion_controller.cc` (`RegisterMcpTools()`). Board architecture and AI coding guidelines are documented in [main/boards/reach-mini/README.md](main/boards/reach-mini/README.md) and [AGENTS.md](AGENTS.md).

<details>
<summary>All device-side MCP tools (15)</summary>

| Tool | Description | Key arguments |
|---|---|---|
| `self.reachmini.dance` | Play a baked dance/move | `move` (see `list_dances`), `cycles` 1–10, `bpm` 60–180 |
| `self.reachmini.list_dances` | List all 120 preset move names | — |
| `self.reachmini.play_user_move` | Play a baked user-recorded move | `name`, `cycles` 1–10 |
| `self.reachmini.list_user_moves` | List baked user moves | — |
| `self.reachmini.set_auto_gesture` | Toggle autonomous gesture engine | `enabled`: true / false |
| `self.reachmini.set_zero` | Save current pose as zero reference | — |
| `self.reachmini.set_trim` | Save per-servo trim | `servo`: `s1..s6`, `trim_value`: `-50..50` |
| `self.reachmini.get_trims` | Read all 6 servo trims | — |
| `self.reachmini.servo_sequences` | Execute custom servo sequence | `sequence`: JSON string |
| `self.reachmini.action` | Basic action | `action`: `home` |
| `self.reachmini.stop` | Stop immediately and return home | — |
| `self.reachmini.get_status` | Query `moving` / `idle` status | — |
| `self.reachmini.get_ip` | Query Wi-Fi IP address | — |
| `self.battery.get_level` | Query battery percentage & charging | — |
| `self.camera.take_photo` | Capture & analyze photo (if fitted) | Server-supplied parameters |

JSON-RPC example (`ws://<device-ip>:8080/ws`):

```json
{"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"self.reachmini.dance","arguments":{"move":"simple_nod","cycles":2,"bpm":114}}}
```

</details>

## License & Credits

FlashReachMini uses **layered licensing** (see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for complete notices):

| Component | License | Details |
|---|---|---|
| **Original FlashCat work** | **CC BY-NC-SA 4.0** | `servo_channel.*`, `servo_platform.*`, Reachy integration & auto-gestures, single-eye UI, web console, keyframe baker, docs & imagery; **non-commercial use only** (commercial licensing requires written permission from FlashCat Technology). See [LICENSE](LICENSE) |
| **Voice & board foundation** | **MIT** | Derived from [xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) and [shanmao1-otto](https://github.com/FlashCat-Jordan/shanmao1-otto); original copyright & MIT text in [licenses/MIT-xiaozhi-esp32.txt](licenses/MIT-xiaozhi-esp32.txt) |
| **Reachy motion & kinematics** | **Apache-2.0** | 20 preset dances and closed-form IK ported from Pollen Robotics' [reachy_mini_dances_library](https://github.com/pollen-robotics/reachy_mini_dances_library) and [reachy_mini_rust_kinematics](https://github.com/pollen-robotics/reachy_mini_rust_kinematics); see [licenses/Apache-2.0.txt](licenses/Apache-2.0.txt) |
| **Other third-party assets** | Respective licenses | Font Awesome icons (CC BY 4.0 / OFL 1.1), gifdec (public domain), etc. — see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) |

- Exterior reproduced from Pollen Robotics' [Reachy Mini](https://github.com/pollen-robotics/reachy_mini) (hardware design files are CC BY-SA-NC and are not included in this repository). Not affiliated with or endorsed by Pollen Robotics; "REACHY" is their registered trademark.
- The servo layer is independently implemented by FlashCat and contains **no GPL servo code**.

## Links

- FlashCat Technology: <https://shanmaotech.cn/>
- Flashduck: <https://github.com/FlashCat-Jordan/Flashduck>
- Shanmao 1 Dev Board Base: <https://github.com/FlashCat-Jordan/shanmao1-otto>
- Docs: [User Guide (中文)](docs/使用说明.md) · [Hardware & Pinout](docs/硬件与引脚.md) · [Baker Tools](tools/reachy_bake/README.md) · [Board Docs](main/boards/reach-mini/README.md)
