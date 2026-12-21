// SPDX-License-Identifier: CC-BY-NC-SA-4.0
// 自动生成文件 —— 由 tools/reachy_bake/bake_keyframes.cc 生成，勿手改。
// 用户用网页控制台「动作录制」面板录制的关键帧，经 baker 重采样后烘焙于此。
// samples 为 [num_samples][6] 的绝对 0-180 度整数值（90=水平），播放时直接下发，
// 不经过 center_deg_/gain（与 servo_sequences / MoveServos 的绝对度语义一致）。

#pragma once
#include <cstdint>

namespace reachy {

constexpr int kUserSampleMs = 25;

struct BakedUserMove {
    const char* name;
    int num_samples;
    const int16_t* samples;  // [num_samples][6], 绝对 0-180 度
};

static const int16_t kUser_wave[] = {
     90, 90, 90, 90, 90, 90,
     90, 90, 90, 90, 90, 90,
     90, 90, 90, 90, 90, 90,
     90, 90, 90, 90, 90, 90,
     93, 87, 90, 90, 90, 90,
     96, 84, 90, 90, 90, 90,
     99, 81, 90, 90, 90, 90,
    102, 78, 90, 90, 90, 90,
    105, 75, 90, 90, 90, 90,
    108, 72, 90, 90, 90, 90,
    111, 69, 90, 90, 90, 90,
    114, 66, 90, 90, 90, 90,
    117, 63, 90, 90, 90, 90,
    120, 60, 90, 90, 90, 90,
    117, 63, 90, 90, 90, 90,
    114, 66, 90, 90, 90, 90,
    111, 69, 90, 90, 90, 90,
    108, 72, 90, 90, 90, 90,
    105, 75, 90, 90, 90, 90,
    102, 78, 90, 90, 90, 90,
     99, 81, 90, 90, 90, 90,
     96, 84, 90, 90, 90, 90,
     93, 87, 90, 90, 90, 90,
     90, 90, 90, 90, 90, 90,
};  // wave: 24 采样 @25ms (0.6s)

inline const BakedUserMove kBakedUserMoves[] = {
    {"wave", 24, kUser_wave},
};
constexpr int kBakedUserMoveCount = 1;

}  // namespace reachy
