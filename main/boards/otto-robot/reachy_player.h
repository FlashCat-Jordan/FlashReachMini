// SPDX-License-Identifier: CC-BY-NC-SA-4.0
#pragma once

// Reachy Mini 舞蹈播放器：读取离线烘焙表(reachy_dances_data.h)，按节拍把 6 个
// stewart 舵机角度下发给底层 ServoChannel。固件不做任何 IK/舞蹈引擎运算——只查表。
//
// servo_deg = center_deg + gain * (delta_mrad/1000) + trim   clamp[0,180]
// 其中 center_deg 由用户用 self.otto.set_reachy_zero 物理标定后存 NVS。

#include "config.h"
#include "servo_channel.h"
#include "reachy_dances_data.h"
#include "reachy_user_moves_data.h"

class ReachyPlayer {
public:
    ReachyPlayer(ServoChannel* servos, const ReachyStewartConfig& cfg);

    // 设置各舵机 trim（来自 NVS，度）
    void SetTrims(const int trim[6]);

    // 从 NVS 加载标定零位；无则用 cfg.default_center_deg
    void LoadZeroFromNvs();

    // 把当前 6 舵机读数固化为零位 center_deg，存 NVS
    void SaveCurrentAsZero();

    // 播放烘焙舞蹈。stop_flag 为 true 时尽快退出。
    bool Play(const char* move_name, int cycles, int bpm, const volatile bool* stop_flag);

    // 播放用户录制的动作（绝对角度烘焙表，不走 center/gain，直接 SetPosition）。
    bool PlayUserMove(const char* move_name, int cycles, const volatile bool* stop_flag);

    // 回到中立位姿（delta=0）
    void Home();

private:
    ServoChannel* servos_;
    const ReachyStewartConfig cfg_;
    float center_deg_[6];
    int  trim_[6];

    void ApplyDelta(const int16_t delta_mrad[6]);
    // 直接按下发绝对角度（0-180），ServoChannel::SetPosition 内部仍叠 trim + 限速。
    void ApplyRaw(const int16_t deg[6]);
    static const reachy::BakedMove* FindMove(const char* name);
    static const reachy::BakedUserMove* FindUserMove(const char* name);
};
