# reachy_bake — 动作与关键帧离线烘焙工具

这个目录**不参与 ESP32 固件编译**，只在电脑上运行。它把 Reachy Mini 风格的动作定义，通过闭式逆运动学（IK）转换成 6 个舵机的 `int16` 毫弧度关节增量，生成固件直接查表播放的 C++ 头文件。

这样做的好处是：ESP32 运行时**不做 IK 计算**，只按时间查表 → 查表值 × gain + 标定零位，得到 6 路舵机的绝对角度；120 套动作也能塞进有限的 Flash。

## 文件说明

| 文件 | 作用 | 许可 |
|---|---|---|
| `reachy_kinematics.cc/.h` | Reachy Mini 6 自由度 Stewart 平台闭式逆运动学，C++ 移植自 [reachy_mini_rust_kinematics](https://github.com/pollen-robotics/reachy_mini_rust_kinematics) | Apache-2.0 |
| `reachy_dances.cc/.h` | 动作原语 + 20 个 Reachy Mini 预设舞（移植自 [reachy_mini_dances_library](https://github.com/pollen-robotics/reachy_mini_dances_library)）+ 100 个闪猫扩展动作 | Apache-2.0 |
| `bake.cc` | 把 `reachy_dances.cc` 的 120 个动作烘焙为 `main/boards/otto-robot/reachy_dances_data.h` | CC BY-NC-SA 4.0 |
| `bake_keyframes.cc` | 把网页控制台录制的关键帧 JSON 烘焙为 `main/boards/otto-robot/reachy_user_moves_data.h` | CC BY-NC-SA 4.0 |
| `keyframes_bake/` | 网页录制的关键帧 JSON 与 `_manifest.txt`（当前内置示例 `wave`） | CC BY-NC-SA 4.0 |

生成的头文件（已提交到仓库）：

- `main/boards/otto-robot/reachy_dances_data.h` — 120 个动作：20 个 Reachy Mini 预设舞 + 100 个闪猫扩展动作（Apache-2.0 衍生数据）
- `main/boards/otto-robot/reachy_user_moves_data.h` — 用户录制动作（当前 1 个示例 `wave`）

编译出的 `bake` / `bake_keyframes` 二进制属于构建产物，已在 `.gitignore` 中忽略，不随仓库分发。

## 环境

- macOS 或 Linux
- `clang++`（支持 C++17）或 g++

IK 自检基准：中立位姿的 6 个关节角约 `±0.6265 rad`（由真机 `kinematics_data.json` 参数得到），烘焙器启动时会检查误差 < 1 mrad 才继续，保证动作表与标定零位同基准。

## 重新烘焙

> 以下命令都要在 `tools/reachy_bake/` 目录下运行（烘焙器使用相对路径写头文件）。生成的数据头文件是自动生成的，不要手改；修改定义后重新运行烘焙并提交生成文件。

### 1. 舞蹈 / 预设动作（120 个）

修改 `reachy_dances.cc/.h` 后：

```bash
cd tools/reachy_bake
clang++ -std=c++17 -O2 bake.cc reachy_kinematics.cc reachy_dances.cc -o bake
./bake
```

输出：`main/boards/otto-robot/reachy_dances_data.h`（`kAvailableMoves` → `kBakedMoves`，当前 120 项）。烘焙结束会打印每个动作的采样数与 IK 不可达警告；请确认没有不可达样本。

### 2. 用户录制的关键帧

1. 网页控制台 →「动作录制」→ 导出 JSON；
2. 保存为 `tools/reachy_bake/keyframes_bake/<name>.json`；
3. 把 `<name>` 加到 `tools/reachy_bake/keyframes_bake/_manifest.txt`（每行一个）；
4. 运行：

```bash
cd tools/reachy_bake
clang++ -std=c++17 -O2 bake_keyframes.cc -o bake_keyframes
./bake_keyframes
```

输出：`main/boards/otto-robot/reachy_user_moves_data.h`（绝对角度 0–180，90=水平）。

烘焙完成后重新编译固件（`idf.py build`）并烧录。

## 数据来源与许可

- [Reachy Mini Dances Library](https://github.com/pollen-robotics/reachy_mini_dances_library) — Apache-2.0；20 个预设舞与动作原语
- [Reachy Mini Rust Kinematics](https://github.com/pollen-robotics/reachy_mini_rust_kinematics) — Apache-2.0；闭式逆运动学
- [Reachy Mini SDK](https://github.com/pollen-robotics/reachy_mini) — 外形来源与运动学数据参考；硬件设计文件为 CC BY-SA-NC
- 100 个扩展动作与关键帧烘焙器由闪猫科技编写（CC BY-NC-SA 4.0）

上游代码/数据的版权归 Pollen Robotics 及其贡献者所有。本目录中移植自上游的代码与烘焙出的数据同时受 Apache License 2.0 约束，全文见 [licenses/Apache-2.0.txt](../../licenses/Apache-2.0.txt)；完整说明见 [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md)。外形来源、非官方声明与商标说明同样见该文件。

固件运行时如何播放（标定零位、gain、trim、限速）见 [main/boards/otto-robot/README.md](../../main/boards/otto-robot/README.md)。
