// SPDX-License-Identifier: Apache-2.0
// Derived from pollen-robotics/reachy_mini_dances_library (Apache-2.0).
// FlashReachMini modifications: C++ port, antenna axes removed, 100 extra moves added.
#ifndef REACHY_DANCES_H
#define REACHY_DANCES_H

// Reachy Mini 舞蹈引擎（C++ 移植，电脑端烘焙工具用）
// 1:1 移植自 pollen-robotics/reachy_mini_dances_library:
//   src/reachy_mini_dances_library/rhythmic_motion.py
//   src/reachy_mini_dances_library/collection/dance.py
// 仅用于离线烘焙，不进 ESP32 固件。天线轴(ant[2])本机无天线，已整体丢弃。

#include <cstdint>

namespace reachy {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kDeg2Rad = kPi / 180.0f;

// 位姿偏移：pos=(x,y,z) 米，ori=(roll,pitch,yaw) 弧度。无天线。
struct MoveOffsets {
    float pos[3] = {0, 0, 0};
    float ori[3] = {0, 0, 0};  // [roll, pitch, yaw]
};

enum Waveform { WF_SIN = 0, WF_COS, WF_SQUARE, WF_TRIANGLE, WF_SAWTOOTH };

struct OscParams {
    float amplitude = 0;
    float subcycles_per_beat = 1.0f;
    float phase_offset = 0.0f;
    Waveform waveform = WF_SIN;
};

struct TransParams {
    float amplitude = 0;
    float duration_in_beats = 1.0f;
    float delay_beats = 0.0f;
    float repeat_every = 0.0f;  // 0 = 一次性
};

// 原语
float oscillation_motion(float t_beats, const OscParams& p);
float transient_motion(float t_beats, const TransParams& p);
MoveOffsets combine_offsets(const MoveOffsets* list, int n);

// 原子轴
MoveOffsets atomic_x_pos(float t, const OscParams& p);
MoveOffsets atomic_y_pos(float t, const OscParams& p);
MoveOffsets atomic_z_pos(float t, const OscParams& p);
MoveOffsets atomic_roll(float t, const OscParams& p);
MoveOffsets atomic_pitch(float t, const OscParams& p);
MoveOffsets atomic_yaw(float t, const OscParams& p);

// ---- 20 个预设舞（每个的默认参数 = AVAILABLE_MOVES 逐字一致）----
MoveOffsets move_simple_nod(float t);
MoveOffsets move_head_tilt_roll(float t);
MoveOffsets move_side_to_side_sway(float t);
MoveOffsets move_dizzy_spin(float t);
MoveOffsets move_stumble_and_recover(float t);
MoveOffsets move_headbanger_combo(float t);
MoveOffsets move_interwoven_spirals(float t);
MoveOffsets move_sharp_side_tilt(float t);
MoveOffsets move_side_peekaboo(float t);
MoveOffsets move_yeah_nod(float t);
MoveOffsets move_uh_huh_tilt(float t);
MoveOffsets move_neck_recoil(float t);
MoveOffsets move_chin_lead(float t);
MoveOffsets move_groovy_sway_and_roll(float t);
MoveOffsets move_chicken_peck(float t);
MoveOffsets move_side_glance_flick(float t);
MoveOffsets move_polyrhythm_combo(float t);
MoveOffsets move_grid_snap(float t);
MoveOffsets move_pendulum_swing(float t);
MoveOffsets move_jackson_square(float t);

// =====================================================================
// 100 个新动作（2026 扩展包）。覆盖：点头/低头、左右看、侧歪、害羞、
// 藏起来、转圈、跳舞、弹跳、情绪表达。仍为 IK 轨迹函数（pos/ori 偏移），
// 由 bake.cc 离线烘焙进 reachy_dances_data.h，经 self.reachmini.dance 播放。
// 动作清单改用 self.reachmini.list_dances 在线查询（描述不内联名字，避免
// 撑爆 tools/list 8000 字节分页）。
// =====================================================================

// --- 点头 / 低头（pitch）---
MoveOffsets move_slow_lower_head(float t);   // 慢慢低下头
MoveOffsets move_gentle_nod(float t);        // 轻轻点头
MoveOffsets move_double_nod(float t);         // 两下点头
MoveOffsets move_deep_bow(float t);           // 深鞠躬
MoveOffsets move_yes_yes(float t);            // 连连点头
MoveOffsets move_sleepy_nod(float t);        // 困倦点头
MoveOffsets move_shy_nod(float t);            // 害羞点头
MoveOffsets move_ponder_nod(float t);         // 沉思点头
MoveOffsets move_respect_bow(float t);        // 致敬鞠躬
MoveOffsets move_tuck_chin(float t);          // 收下巴
MoveOffsets move_nod_and_tilt(float t);      // 点头加侧歪
MoveOffsets move_eager_nod(float t);          // 急切点头

// --- 左右看 / 摇头（yaw）---
MoveOffsets move_look_left_right(float t);    // 左右看
MoveOffsets move_quick_glance(float t);       // 快速瞥
MoveOffsets move_double_take(float t);        // 回头看
MoveOffsets move_curious_scan(float t);       // 好奇扫视
MoveOffsets move_watchful(float t);           // 警觉张望
MoveOffsets move_shy_glance(float t);         // 害羞一瞥
MoveOffsets move_suspicious_look(float t);    // 狐疑打量
MoveOffsets move_nod_no_no(float t);          // 摇头说不
MoveOffsets move_peek_left(float t);          // 偷看左
MoveOffsets move_peek_right(float t);         // 偷看右
MoveOffsets move_scanning_horizon(float t);   // 扫视地平线
MoveOffsets move_alert_turn(float t);         // 警觉转头
MoveOffsets move_owl_sweep(float t);          // 猫头鹰扫视

// --- 害羞 / 躲闪（combo）---
MoveOffsets move_shy_hide(float t);           // 害羞躲
MoveOffsets move_coy_tuck(float t);           // 怯生生
MoveOffsets move_bashful(float t);            // 腼腆
MoveOffsets move_shy_peek_back(float t);     // 害羞偷看
MoveOffsets move_flinch(float t);             // 退缩
MoveOffsets move_shy_bounce(float t);         // 害羞蹦跶
MoveOffsets move_embarrassed(float t);        // 尴尬
MoveOffsets move_timid_nod(float t);          // 胆怯点头

// --- 藏起来（z 下沉 + 收）---
MoveOffsets move_hide_down(float t);          // 缩下去
MoveOffsets move_duck_down(float t);          // 猛低头
MoveOffsets move_sink_and_peek(float t);     // 缩下去偷看
MoveOffsets move_turtle_tuck(float t);        // 缩脖子
MoveOffsets move_crouch_hide(float t);       // 蹲下藏
MoveOffsets move_peekaboo_hide(float t);     // 躲猫猫藏
MoveOffsets move_shrink_back(float t);       // 缩回

// --- 转圈 / 螺旋（roll+yaw）---
MoveOffsets move_slow_spin(float t);          // 慢转圈
MoveOffsets move_spiral_roll_pitch(float t);  // 螺旋侧倾
MoveOffsets move_vortex(float t);             // 漩涡
MoveOffsets move_corkscrew(float t);          // 开塞钻
MoveOffsets move_wobble_spin(float t);       // 摇晃转
MoveOffsets move_helicopter(float t);         // 直升机
MoveOffsets move_orbit(float t);             // 轨道
MoveOffsets move_spin_and_recover(float t);   // 转完恢复
MoveOffsets move_twirl(float t);             // 旋转

// --- 跳舞（多轴节奏）---
MoveOffsets move_happy_dance(float t);        // 开心跳
MoveOffsets move_groove_bounce(float t);     // 律动蹦
MoveOffsets move_hip_sway(float t);          // 扭胯
MoveOffsets move_bouncy_castle(float t);     // 蹦床
MoveOffsets move_freestyle(float t);         // 自由式
MoveOffsets move_robot_dance(float t);       // 机器舞
MoveOffsets move_disco_point(float t);       // 迪斯科指
MoveOffsets move_funk_step(float t);         // 放克步
MoveOffsets move_shimmy(float t);            // 摆腰
MoveOffsets move_boogie(float t);            // 布吉
MoveOffsets move_twerk_bounce(float t);      // 抖蹦
MoveOffsets move_salsa(float t);             // 萨尔萨
MoveOffsets move_headbang_fast(float t);     // 快甩头
MoveOffsets move_pop_and_lock(float t);      // 机械锁舞
MoveOffsets move_wave_dance(float t);        // 波浪舞
MoveOffsets move_mamba(float t);             // 曼巴

// --- 弹跳（z）---
MoveOffsets move_gentle_bounce(float t);     // 轻弹
MoveOffsets move_bounce_and_nod(float t);     // 蹦着点头
MoveOffsets move_spring_up(float t);         // 弹起
MoveOffsets move_pogo(float t);              // 蹦蹦跳
MoveOffsets move_float_bob(float t);         // 漂浮
MoveOffsets move_heartbeat(float t);         // 心跳
MoveOffsets move_breathe(float t);           // 呼吸

// --- 侧歪（roll）---
MoveOffsets move_head_tilt_slow(float t);    // 慢歪头
MoveOffsets move_wobble_head(float t);       // 摇晃头
MoveOffsets move_drunken_sway(float t);      // 醉摇
MoveOffsets move_off_balance(float t);       // 失衡
MoveOffsets move_lean_left(float t);         // 左倾
MoveOffsets move_lean_right(float t);        // 右倾
MoveOffsets move_floppy(float t);            // 松垮
MoveOffsets move_swing_low(float t);         // 大幅慢摆
MoveOffsets move_zigzag(float t);            // 折线摆

// --- 情绪表达（bespoke）---
MoveOffsets move_surprised(float t);         // 惊讶
MoveOffsets move_thinking(float t);          // 思考
MoveOffsets move_laughing(float t);          // 大笑
MoveOffsets move_sleepy(float t);           // 困倦
MoveOffsets move_alert_gaze(float t);        // 警觉凝视
MoveOffsets move_confused(float t);          // 困惑
MoveOffsets move_happy_bounce(float t);      // 开心蹦
MoveOffsets move_sad_droop(float t);        // 难过垂头
MoveOffsets move_angry_shake(float t);       // 生气摇头
MoveOffsets move_bored_sag(float t);        // 无聊下垂
MoveOffsets move_curious_lean(float t);     // 好奇探身
MoveOffsets move_scared_cower(float t);     // 害怕缩
MoveOffsets move_excited_wiggle(float t);   // 兴奋扭动
MoveOffsets move_proud_lift(float t);       // 骄傲昂首
MoveOffsets move_shy_blush(float t);        // 害羞脸红
MoveOffsets move_drowsy(float t);          // 昏昏欲睡
MoveOffsets move_flirt_flip(float t);       // 撩发
MoveOffsets move_sassy_swing(float t);      // 火辣摇摆
MoveOffsets move_wave_hello(float t);        // 打招呼挥手

struct MoveDef {
    const char* name;
    MoveOffsets (*fn)(float);
    int default_duration_beats;
};

// AVAILABLE_MOVES 表（顺序与 Python 字典一致）
extern const MoveDef kAvailableMoves[];
extern const int kNumMoves;

}  // namespace reachy

#endif  // REACHY_DANCES_H
