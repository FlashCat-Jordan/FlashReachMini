// SPDX-License-Identifier: CC-BY-NC-SA-4.0
#pragma once

#include "lvgl.h"

// Reachy Mini 风格的单眼。
//
// 屏幕是 240×240 正方形，但只有居中的圆形区域可见（直径 ≈ 160，
// 圆心 (120,120)），圆外一律纯黑。这只眼就是 Reachy 的脸：
//   白色巩膜填满可见圆 → 蓝色虹膜圆 → 黑色瞳孔 → 上下眼皮眨眼。
//
// 全部 lv_obj 在 LVGL 线程的 lv_timer 回调里更新，无需加锁。
// 调用方在 SetupUI() 里 Create()，再建一个 ~30fps lv_timer 调 Tick()。
class ReachyEye {
public:
    // 在 parent（通常是被拉成全屏的 emoji_box_）里构建眼睛。screen_size=240。
    void Create(lv_obj_t* parent, int screen_size);

    // 状态联动：standby / connecting / listening / speaking / idle
    void SetStatus(const char* status);

    // 每帧推进：瞳孔轨迹 + 眨眼。在 lv_timer(~33ms) 回调里调用。
    void Tick();

private:
    lv_obj_t* parent_ = nullptr;
    lv_obj_t* sclera_ = nullptr;   // 白色巩膜（可见圆，clip 容器）
    lv_obj_t* iris_ = nullptr;     // 蓝色虹膜（sclera 子对象，移动 = 视线）
    lv_obj_t* pupil_ = nullptr;    // 黑色瞳孔（iris 子对象）
    lv_obj_t* upper_lid_ = nullptr;  // 上眼皮（黑，盖住巩膜上半）
    lv_obj_t* lower_lid_ = nullptr;  // 下眼皮（黑，盖住巩膜下半）

    // 眼睛下方的三点状态指示：聆听=缓慢呼吸，说话=上下波动，待机=隐藏。
    lv_obj_t* dots_[3] = {};

    int screen_ = 240;       // 屏幕边长
    int sclera_size_ = 160;  // 巩膜直径
    int iris_size_ = 72;     // 虹膜直径
    int pupil_size_ = 34;    // 瞳孔直径

    // 视线偏移（px，相对虹膜中心），由 Tick 计算
    float gaze_x_ = 0.0f;
    float gaze_y_ = 0.0f;

    // 眨眼：blink_end_ > 0 表示正在眨，记录结束时刻(ms)
    uint32_t blink_end_ = 0;
    uint32_t next_blink_ = 0;
    bool closing_ = true;  // 眨眼当前阶段：true=闭合中, false=张开中

    char status_[16] = "standby";

    void BuildLid(lv_obj_t** lid, int y_base);
    void ScheduleBlink(uint32_t now);
    void UpdateBlink(uint32_t now);
    void UpdateGaze(uint32_t now);
    void ApplyGaze();
    void UpdateDots(uint32_t now);  // 眼下三点指示器
};
