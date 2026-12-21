# AGENTS.md

## Project

This repository is the public firmware source for **FlashReachMini / ReachMini** — a Reachy Mini-style desktop robot built on the **Shanmao 1 all-in-one robot development board (ESP32-S3)** with six FlashCat clutch 9 g servos.

- Target: ESP32-S3
- Board: `main/boards/otto-robot/` (board identity `otto-robot`, board type `BOARD_TYPE_OTTO_ROBOT`)
- Only `main/boards/common/` and `main/boards/otto-robot/` are kept. Do not re-add other boards or the upstream multi-board selection chain.
- Base: xiaozhi-esp32 (MIT), project name `xiaozhi`, version `2.2.6`
- Products: the firmware keeps board ID `otto-robot` and project name `xiaozhi` for OTA/hardware compatibility. Do not rename them casually.

## Exterior & licensing

- The exterior is reproduced from **Reachy Mini** (Pollen Robotics). Never claim it as an original design.
- This project is not affiliated with Pollen Robotics. Keep the non-affiliation statement in README and `THIRD_PARTY_NOTICES.md`. "REACHY" is a registered US trademark of Pollen Robotics.
- Do **not** add Reachy Mini CAD / 3D model / hardware design files to this repo. Reachy Mini hardware design files are CC BY-SA-NC.
- Licensing is layered: original FlashCat work (Reachy integration, servo channel/platform, eye UI, web console, docs, images) is **CC BY-NC-SA 4.0 (non-commercial; personal study/research; commercial use needs written permission)**; xiaozhi-derived code stays **MIT**; Reachy-derived motion/kinematics code and baked tables stay **Apache-2.0**.
- Keep the upstream notices (`THIRD_PARTY_NOTICES.md`, `licenses/MIT-xiaozhi-esp32.txt`, `licenses/Apache-2.0.txt`). Do not relicense upstream-derived files.
- The servo PWM/platform layer (`servo_channel.*`, `servo_platform.*`) is an original FlashCat implementation. Do **not** reintroduce the old OttoDIY/Obijuan GPL oscillator or Otto gait code; the repo intentionally contains no GPL-derived servo code.
- Do not add upstream code with non-commercial-incompatible licenses (e.g. GPL) — it would conflict with the CC BY-NC-SA license on the original parts.
- Keep the images as provided by FlashCat (screenshots/renders by Jordan + site photo); do not claim third-party CAD models.

## Hardware facts

- 6 × FlashCat custom high-performance clutch 9 g servos = Stewart platform joints `s1..s6` (not Otto legs/feet/hands).
- GPIO mapping (camera-version pins, default): s1=GPIO5, s2=GPIO43, s3=GPIO6, s4=GPIO44, s5=GPIO4, s6=GPIO7. Configurable via `REACHY_STEWART_CONFIG` in `config.h`.
- `CAMERA_VERSION_CONFIG` is the default pin set (`OTTO_HARDWARE_VERSION=AUTO`); camera module is optional (OV2640 / OV3660 / GC2145 auto-detect).
- Display: 240×240 ST7789 SPI LCD, Reachy-style single-eye UI.
- Audio: full-duplex I²S, 16 kHz in/out.
- Camera capture is VGA 640×480 (not 240×240). Do not revert this without understanding the preview/upload crop.
- Servo PWM: 50 Hz, 500–2500 µs, 700 °/s slew limit (`SERVO_LIMIT_DEFAULT`).
- Zero pose and trims are stored in NVS (`reachy_zero`, `otto_trims`); full-flash erases them.

## Architecture

- `main/application.*`: Xiaozhi app loop, state machine, provisioning/activation.
- `main/mcp_server.*`: generic MCP server + tools.
- `main/audio/`, `main/display/`, `main/protocols/`: shared Xiaozhi subsystems.
- `main/boards/common/`: board helpers, Wi-Fi, camera, battery, audio codecs.
- `main/boards/otto-robot/`:
  - `otto_robot.cc`: board init (display, buttons, audio, camera, power, web console).
  - `otto_controller.cc`: action queue, MCP tools, calibration, 1 Hz auto-gesture engine.
  - `reachy_player.cc/.h`: lookup-table playback, NVS zero/trims.
  - `reachy_eye.cc/.h`: single-eye LVGL UI.
  - `reachy_*_data.h`: auto-generated baked tables — do not hand-edit.
  - `servo_channel.*`: per-servo 50 Hz LEDC PWM, trim, clamp and rate limit.
  - `servo_platform.*`: 6-channel platform: AttachAll, SetTrims, MoveTo (cosine easing), Oscillate.
  - `websocket_control_server.cc`: built-in web console + JSON-RPC WS on :8080.
- `tools/reachy_bake/`: offline motion/keyframe bakers (not part of the firmware build).
- `docs/`: user guide, hardware/pinout, product images.
- `sdkconfig.defaults*`: board type, target defaults, language/wake word.

## Build

Use **ESP-IDF 5.5.x** (v5.5.5 tested). ESP-IDF 6.0.1 fails dependency solving on `espressif/touch_button_sensor`, so do not recommend or force 6.x for this tree.

```bash
source ~/esp/esp-idf/export.sh      # 5.5.x (v5.5.5 on this machine)
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/cu.usbmodemXXXX flash monitor
```

- There is no `scripts/build.py` in this tree; use `idf.py` directly.
- `sdkconfig`/`build`/`managed_components`/`dependencies.lock` are ignored; keep them out of commits.
- Defaults: Simplified Chinese, AFE wake word "你好小智" (`CONFIG_USE_AFE_WAKE_WORD=y`, `CONFIG_SR_WN_WN9_NIHAOXIAOZHI_TTS=y`), `BOARD_TYPE_OTTO_ROBOT`, partition table `partitions/v2/16m.csv`.
- Do not commit generated assets or `.bin` files.
- Build success is not hardware validation. State what still needs a real robot (directions, limits, audio, battery, camera).

## Motion data

- 120 baked moves = 20 Reachy Mini preset dances + 100 FlashCat extensions (`reachy_dances_data.h`). The unwired 85-emotion dataset and bake scripts are intentionally not part of this public repo.
- User moves from the web console keyframes (`reachy_user_moves_data.h`; current example `wave`).
- Bakers must be run from `tools/reachy_bake/` (they write via relative paths). Regenerate and rebuild after changing motion definitions; never edit generated headers by hand.
- IK self-test must pass (< 1 mrad vs neutral pose) before baking.

## Safety / rules

- Calibrate the zero pose before playing any motion. Play small moves first and confirm direction/limits.
- The auto-gesture engine only enqueues short moves; it must not stack moves or interrupt active actions.
- Do not remove the 700 °/s servo limit without hardware confirmation.
- The web console has no authentication. Do not expose it to the public internet; do not add cloud exposure without auth.
- Keep MCP motion descriptions short — do not inline the 120 action names into `self.otto.dance` (tools/list 8 KB pagination limit). Use `list_dances` / `list_user_moves`.
- Do not claim Reachy Mini as original design; keep attribution, trademark and non-affiliation notices. Do not add CAD/3D models.
- App partition headroom is ~2% (~90 KB). Do not add large tables without checking `idf.py size` / partition layout.
- Keep the servo layer original (no GPL OttoDIY code); the public tree must remain free of GPL-derived servo files.
- Images are screenshots/renders taken by Jordan and a site photo; keep credits neutral ("provided by FlashCat").
- Format touched C/C++ with `.clang-format`; avoid mass reformatting unrelated files.
- Keep the repository clean: no Reachy hardware CAD, no raw datasets, no local paths/secrets, no generated binaries.
