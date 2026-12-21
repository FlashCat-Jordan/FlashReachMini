// SPDX-License-Identifier: CC-BY-NC-SA-4.0
#pragma once

// FlashReachMini 的 6 路舵机平台底层。
// 6 路舵机作为 Reachy Mini 同款 Stewart 并联平台的 s1..s6 使用，本模块只负责：
// 引脚挂载、trim、限速、余弦缓动 MoveTo 与 servo_sequences 的 osc 振荡输出。
// 舞蹈/情绪动作由 ReachyPlayer 直接查表播放，不经过这里的 MoveTo。
// FlashReachMini 原创实现。

#include "driver/gpio.h"
#include "servo_channel.h"

#define SERVO_COUNT 6

// -- 舵机限速默认值 degree/sec
#define SERVO_LIMIT_DEFAULT 700

// stewart 关节索引（= 通道数组下标）
#define STEWART_1 0
#define STEWART_2 1
#define STEWART_3 2
#define STEWART_4 3
#define STEWART_5 4
#define STEWART_6 5

class ServoPlatform {
public:
    ServoPlatform();
    ~ServoPlatform();

    // s1..s6 对应 6 个舵机引脚；顺序见 config.h 与 README。
    void Init(int s1, int s2, int s3, int s4, int s5, int s6);
    void AttachAll();
    void DetachAll();

    void SetTrims(int t1, int t2, int t3, int t4, int t5, int t6);

    // 以余弦缓动把 6 路舵机移动到绝对角度（0–180°）。
    void MoveTo(uint32_t duration_ms, const int targets[SERVO_COUNT]);

    // servo_sequences 的 osc 模式：绕 center 以 amplitude 做正弦摆动。
    // amplitude 单位度，center 0–180°，phase 单位弧度，cycles 支持小数。
    void Oscillate(const int amplitude[SERVO_COUNT], const int center[SERVO_COUNT], int period_ms,
                   const float phase_rad[SERVO_COUNT], float cycles);

    void SetRateLimit(int degrees_per_second = SERVO_LIMIT_DEFAULT);
    void DisableRateLimit();

    ServoChannel* GetChannels() { return channels_; }

private:
    ServoChannel channels_[SERVO_COUNT];
    int pins_[SERVO_COUNT];

    bool channel_present(int index) const { return pins_[index] >= 0; }
};
