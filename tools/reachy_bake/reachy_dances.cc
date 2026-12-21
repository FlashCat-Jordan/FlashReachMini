// SPDX-License-Identifier: Apache-2.0
// C++ port / extension of pollen-robotics/reachy_mini_dances_library (Apache-2.0).
#include "reachy_dances.h"
#include <cmath>

namespace reachy {

constexpr float d2r(float deg) { return deg * kDeg2Rad; }

static inline float fmod1(float x) {  // x mod 1, result in [0,1)
    float r = std::fmod(x, 1.0f);
    if (r < 0) r += 1.0f;
    return r;
}
static inline float clip01(float t) { return t < 0 ? 0 : (t > 1 ? 1 : t); }
static inline float ease_smooth(float t) { t = clip01(t); return t * t * (3.0f - 2.0f * t); }
static inline float signf(float v) { return v > 0 ? 1.0f : (v < 0 ? -1.0f : 0.0f); }

static inline MoveOffsets add(const MoveOffsets& a, const MoveOffsets& b) {
    MoveOffsets r;
    for (int i = 0; i < 3; i++) { r.pos[i] = a.pos[i] + b.pos[i]; r.ori[i] = a.ori[i] + b.ori[i]; }
    return r;
}

// ───────────────────────── 原语 ─────────────────────────
float oscillation_motion(float t_beats, const OscParams& p) {
    const float phase = 2.0f * kPi * (p.subcycles_per_beat * t_beats + p.phase_offset);
    switch (p.waveform) {
        case WF_SIN:      return p.amplitude * std::sin(phase);
        case WF_COS:      return p.amplitude * std::cos(phase);
        case WF_SQUARE:   return p.amplitude * signf(std::sin(phase));
        case WF_TRIANGLE: return p.amplitude * (2.0f / kPi) * std::asin(std::sin(phase));
        case WF_SAWTOOTH: return p.amplitude * (2.0f * fmod1(phase / (2.0f * kPi)) - 1.0f);
    }
    return 0.0f;
}

float transient_motion(float t_beats, const TransParams& p) {
    float start_time;
    if (p.repeat_every > 0.0f) {
        start_time = std::floor((t_beats - p.delay_beats) / p.repeat_every) * p.repeat_every + p.delay_beats;
    } else {
        start_time = p.delay_beats;
    }
    if (t_beats >= start_time && t_beats < start_time + p.duration_in_beats) {
        float t_norm = (t_beats - start_time) / p.duration_in_beats;
        return p.amplitude * ease_smooth(t_norm);
    }
    return 0.0f;
}

MoveOffsets combine_offsets(const MoveOffsets* list, int n) {
    MoveOffsets r;
    for (int i = 0; i < n; i++) r = add(r, list[i]);
    return r;
}

// ───────────────────────── 原子轴 ─────────────────────────
MoveOffsets atomic_x_pos(float t, const OscParams& p) { MoveOffsets r; r.pos[0] = oscillation_motion(t, p); return r; }
MoveOffsets atomic_y_pos(float t, const OscParams& p) { MoveOffsets r; r.pos[1] = oscillation_motion(t, p); return r; }
MoveOffsets atomic_z_pos(float t, const OscParams& p) { MoveOffsets r; r.pos[2] = oscillation_motion(t, p); return r; }
MoveOffsets atomic_roll(float t, const OscParams& p)  { MoveOffsets r; r.ori[0] = oscillation_motion(t, p); return r; }
MoveOffsets atomic_pitch(float t, const OscParams& p) { MoveOffsets r; r.ori[1] = oscillation_motion(t, p); return r; }
MoveOffsets atomic_yaw(float t, const OscParams& p)  { MoveOffsets r; r.ori[2] = oscillation_motion(t, p); return r; }

// ───────────────────────── 20 个预设舞（默认参数 = AVAILABLE_MOVES 逐字一致）─────────
// 天线项(ant)本机无天线，已整体丢弃。

MoveOffsets move_simple_nod(float t) {
    OscParams base{d2r(20), 1.0f, 0.0f, WF_SIN};
    return atomic_pitch(t, base);
}

MoveOffsets move_head_tilt_roll(float t) {
    OscParams base{d2r(15), 0.5f, 0.0f, WF_SIN};
    return atomic_roll(t, base);
}

MoveOffsets move_side_to_side_sway(float t) {
    OscParams base{0.04f, 0.5f, 0.0f, WF_SIN};
    return atomic_y_pos(t, base);
}

MoveOffsets move_dizzy_spin(float t) {
    OscParams roll{d2r(15), 0.25f, 0.0f, WF_SIN};
    OscParams pitch{d2r(15), 0.25f, 0.25f, WF_SIN};
    return add(atomic_roll(t, roll), atomic_pitch(t, pitch));
}

MoveOffsets move_stumble_and_recover(float t) {
    OscParams yaw{d2r(25), 0.25f, 0.0f, WF_SIN};
    OscParams pitch{d2r(10), 0.5f, 0.0f, WF_SIN};           // subcycles*2
    OscParams sway{0.015f, 0.25f, 0.5f, WF_SIN};            // phase+0.5
    return add(add(atomic_yaw(t, yaw), atomic_pitch(t, pitch)), atomic_y_pos(t, sway));
}

MoveOffsets move_headbanger_combo(float t) {
    OscParams nod{d2r(30), 1.0f, 0.0f, WF_SIN};
    OscParams bounce{0.015f, 1.0f, 0.1f, WF_SIN};          // phase+0.1
    return add(atomic_pitch(t, nod), atomic_z_pos(t, bounce));
}

MoveOffsets move_interwoven_spirals(float t) {
    OscParams roll{d2r(15), 0.125f, 0.0f, WF_SIN};
    OscParams pitch{d2r(20), 0.25f, 0.25f, WF_SIN};
    OscParams yaw{d2r(25), 0.5f, 0.5f, WF_SIN};
    return add(add(atomic_roll(t, roll), atomic_pitch(t, pitch)), atomic_yaw(t, yaw));
}

MoveOffsets move_sharp_side_tilt(float t) {
    OscParams base{d2r(22), 1.0f, 0.0f, WF_TRIANGLE};
    return atomic_roll(t, base);
}

MoveOffsets move_side_peekaboo(float t) {
    const float z_amp = 0.04f, y_amp = 0.03f, pitch_amp = d2r(20);
    const float period = 10.0f;
    float tp = std::fmod(t, period);
    if (tp < 0) tp += period;
    MoveOffsets r;
    float tt;
    if (tp < 1.0f) {
        tt = tp / 1.0f;
        r.pos[2] = -z_amp * ease_smooth(tt);
    } else if (tp < 3.0f) {
        tt = (tp - 1.0f) / 2.0f;
        r.pos[2] = -z_amp * (1.0f - ease_smooth(tt));
        r.pos[1] = y_amp * ease_smooth(tt);
        r.ori[1] = pitch_amp * std::sin(clip01(tt) * kPi);
    } else if (tp < 5.0f) {
        tt = (tp - 3.0f) / 2.0f;
        r.pos[2] = -z_amp * ease_smooth(tt);
        r.pos[1] = y_amp * (1.0f - ease_smooth(tt));
    } else if (tp < 7.0f) {
        tt = (tp - 5.0f) / 2.0f;
        r.pos[2] = -z_amp * (1.0f - ease_smooth(tt));
        r.pos[1] = -y_amp * ease_smooth(tt);
        r.ori[1] = -pitch_amp * std::sin(clip01(tt) * kPi);
    } else if (tp < 9.0f) {
        tt = (tp - 7.0f) / 2.0f;
        r.pos[2] = -z_amp * ease_smooth(tt);
        r.pos[1] = -y_amp * (1.0f - ease_smooth(tt));
    } else {
        tt = (tp - 9.0f) / 1.0f;
        r.pos[2] = -z_amp * (1.0f - ease_smooth(tt));
    }
    return r;
}

MoveOffsets move_yeah_nod(float t) {
    const float amp = d2r(15);
    const float spb = 1.0f;
    float repeat_every = 1.0f / spb;                       // 1.0
    TransParams nod1{amp, repeat_every * 0.4f, 0.0f, repeat_every};
    TransParams nod2{amp * 0.7f, repeat_every * 0.3f, repeat_every * 0.5f, repeat_every};
    float v = transient_motion(t, nod1) + transient_motion(t, nod2);
    MoveOffsets r; r.ori[1] = v;
    return r;
}

MoveOffsets move_uh_huh_tilt(float t) {
    OscParams p{d2r(15), 0.5f, 0.0f, WF_SIN};
    return add(atomic_roll(t, p), atomic_pitch(t, p));
}

MoveOffsets move_neck_recoil(float t) {
    const float amp_m = 0.015f, spb = 0.5f;
    float repeat_every = 1.0f / spb;                       // 2.0
    TransParams recoil{-amp_m, repeat_every * 0.3f, 0.0f, repeat_every};
    MoveOffsets r; r.pos[0] = transient_motion(t, recoil);
    return r;
}

MoveOffsets move_chin_lead(float t) {
    OscParams x{0.02f, 0.5f, 0.0f, WF_SIN};
    OscParams pitch{d2r(15), 0.5f, -0.25f, WF_SIN};       // phase-0.25
    return add(atomic_x_pos(t, x), atomic_pitch(t, pitch));
}

MoveOffsets move_groovy_sway_and_roll(float t) {
    OscParams sway{0.03f, 0.5f, 0.0f, WF_SIN};
    OscParams roll{d2r(15), 0.5f, 0.25f, WF_SIN};          // phase+0.25
    return add(atomic_y_pos(t, sway), atomic_roll(t, roll));
}

MoveOffsets move_chicken_peck(float t) {
    const float amp_m = 0.02f, spb = 1.0f;
    float repeat_every = 1.0f / spb;                       // 1.0
    TransParams x{amp_m, repeat_every * 0.8f, 0.0f, repeat_every};
    TransParams pitch{amp_m * 5.0f, repeat_every * 0.8f, 0.0f, repeat_every};
    MoveOffsets r;
    r.pos[0] = transient_motion(t, x);
    r.ori[1] = transient_motion(t, pitch);
    return r;
}

MoveOffsets move_side_glance_flick(float t) {
    const float yaw_amp = d2r(45), spb = 0.25f;
    float period = 1.0f / spb;                             // 4.0
    float tp = std::fmod(t, period);
    if (tp < 0) tp += period;
    float yaw = 0.0f;
    if (tp < 0.125f * period) {
        yaw = yaw_amp * ease_smooth(tp / (0.125f * period));
    } else if (tp < 0.375f * period) {
        yaw = yaw_amp;
    } else {
        yaw = yaw_amp * (1.0f - ease_smooth((tp - 0.375f * period) / (0.625f * period)));
    }
    MoveOffsets r; r.ori[2] = yaw;
    return r;
}

MoveOffsets move_polyrhythm_combo(float t) {
    OscParams sway{0.02f, 1.0f / 3.0f, 0.0f, WF_SIN};
    OscParams nod{d2r(10), 1.0f / 2.0f, 0.0f, WF_SIN};
    return add(atomic_y_pos(t, sway), atomic_pitch(t, nod));
}

MoveOffsets move_grid_snap(float t) {
    const float amp = d2r(20), spb = 0.25f;
    float period = 1.0f / spb;                            // 4.0
    float tp = std::fmod(t, period);
    if (tp < 0) tp += period;
    int current_step = (int)std::floor(tp / (period / 5.0f));
    if (current_step > 4) current_step = 4;
    float yaw = 0, pitch = 0;
    switch (current_step) {
        case 0: yaw =  amp;  pitch =  amp;  break;        // top-right
        case 1: yaw =  amp;  pitch = -amp;  break;        // bottom-right
        case 2: yaw = -amp;  pitch = -amp;  break;        // bottom-left
        case 3: yaw = -amp;  pitch =  amp;  break;        // top-left
        default: yaw = 0;     pitch = 0;     break;       // center
    }
    MoveOffsets r; r.ori[1] = pitch; r.ori[2] = yaw;
    return r;
}

MoveOffsets move_pendulum_swing(float t) {
    OscParams base{d2r(25), 0.25f, 0.0f, WF_SIN};
    return atomic_roll(t, base);
}

MoveOffsets move_jackson_square(float t) {
    const float y_amp = 0.035f, z_amp = 0.025f, twitch_amp = d2r(20), z_offset = -0.01f;
    const float period = 10.0f, leg = 2.0f;
    float tp = std::fmod(t, period);
    if (tp < 0) tp += period;
    // path_points: P0..P4 (x always 0)
    const float px[5][3] = {
        {0, 0,        z_offset},              // P0
        {0, y_amp,    z_amp + z_offset},      // P1
        {0, -y_amp,   z_amp + z_offset},      // P2
        {0, -y_amp,  -z_amp + z_offset},      // P3
        {0, y_amp,   -z_amp + z_offset},      // P4
    };
    TransParams twitch{twitch_amp, 0.3f, leg - 0.15f, leg};
    float twitch_val = transient_motion(t, twitch);
    int leg_idx = (int)std::floor(tp / leg);
    if (leg_idx > 4) leg_idx = 4;
    int twitch_number = (int)std::floor(t / leg);
    float dir = (twitch_number % 2 == 0) ? 1.0f : -1.0f;
    float progress = std::fmod(tp, leg) / leg;
    float eased = ease_smooth(progress);
    const float* sp = px[leg_idx];
    const float* ep = px[(leg_idx + 1) % 5];
    MoveOffsets r;
    r.pos[0] = sp[0] + (ep[0] - sp[0]) * eased;
    r.pos[1] = sp[1] + (ep[1] - sp[1]) * eased;
    r.pos[2] = sp[2] + (ep[2] - sp[2]) * eased;
    r.ori[0] = twitch_val * dir;
    return r;
}

// ───────────────────────── 100 个新动作（2026 扩展包）─────────
// 用 Rec/combo 组合原语轴；纯振荡型用 combo，一次性手势用 transient_motion，
// 复杂序列用分段（仿 side_peekaboo）。axis: 0=x 1=y 2=z 3=roll 4=pitch 5=yaw。

struct Rec { int axis; float amp; float spb; float phase; Waveform wf; };
static MoveOffsets combo(float t, const Rec* r, int n) {
    MoveOffsets out;
    for (int i = 0; i < n; i++) {
        OscParams p{r[i].amp, r[i].spb, r[i].phase, r[i].wf};
        MoveOffsets m;
        switch (r[i].axis) {
            case 0: m = atomic_x_pos(t, p); break;
            case 1: m = atomic_y_pos(t, p); break;
            case 2: m = atomic_z_pos(t, p); break;
            case 3: m = atomic_roll(t, p);  break;
            case 4: m = atomic_pitch(t, p); break;
            case 5: m = atomic_yaw(t, p);   break;
        }
        out = add(out, m);
    }
    return out;
}

// --- 点头 / 低头（pitch）---
MoveOffsets move_slow_lower_head(float t) {
    TransParams p{-d2r(18), 2.5f, 0.0f, 0.0f};   // 2.5 拍缓降 -18°，保持
    MoveOffsets r; r.ori[1] = transient_motion(t, p); return r;
}
MoveOffsets move_gentle_nod(float t) {
    static const Rec r[] = {{4, d2r(12), 0.5f, 0.0f, WF_SIN}};
    return combo(t, r, 1);
}
MoveOffsets move_double_nod(float t) {
    TransParams n1{d2r(15), 0.35f, 0.0f, 2.0f};
    TransParams n2{d2r(13), 0.35f, 1.0f, 2.0f};
    MoveOffsets r; r.ori[1] = transient_motion(t, n1) + transient_motion(t, n2); return r;
}
MoveOffsets move_deep_bow(float t) {
    static const Rec r[] = {{4, d2r(30), 0.25f, 0.25f, WF_SIN}};  // 4 拍内下上一个大弧
    return combo(t, r, 1);
}
MoveOffsets move_yes_yes(float t) {
    static const Rec r[] = {{4, d2r(15), 1.0f, 0.0f, WF_SIN}};
    return combo(t, r, 1);
}
MoveOffsets move_sleepy_nod(float t) {
    // 慢且递减幅度：用低频 sin，周期=8 拍，只走前半弧（下沉）
    static const Rec r[] = {{4, d2r(16), 0.0625f, 0.0f, WF_SIN}};  // 0.0625 cyc/beat → 8 拍一周
    return combo(t, r, 1);
}
MoveOffsets move_shy_nod(float t) {
    static const Rec r[] = {
        {4, d2r(10), 1.0f, 0.0f, WF_SIN},
        {3, d2r(6),  0.5f, 0.25f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_ponder_nod(float t) {
    TransParams n1{d2r(12), 0.6f, 0.5f, 3.0f};
    MoveOffsets r; r.ori[1] = transient_motion(t, n1); return r;
}
MoveOffsets move_respect_bow(float t) {
    TransParams p{-d2r(28), 1.5f, 0.3f, 0.0f};   // 鞠躬到底，长保持
    MoveOffsets r; r.ori[1] = transient_motion(t, p); return r;
}
MoveOffsets move_tuck_chin(float t) {
    static const Rec r[] = {
        {4, d2r(15), 0.125f, 0.0f, WF_SIN},
        {2, -0.02f, 0.125f, 0.0f, WF_SIN},       // 同时后缩
    };
    return combo(t, r, 2);
}
MoveOffsets move_nod_and_tilt(float t) {
    static const Rec r[] = {
        {4, d2r(15), 0.5f, 0.0f, WF_SIN},
        {3, d2r(12), 0.5f, 0.25f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_eager_nod(float t) {
    static const Rec r[] = {{4, d2r(12), 2.0f, 0.0f, WF_SIN}};
    return combo(t, r, 1);
}

// --- 左右看 / 摇头（yaw）---
MoveOffsets move_look_left_right(float t) {
    static const Rec r[] = {{5, d2r(35), 0.25f, 0.0f, WF_TRIANGLE}};  // 三角平滑左右
    return combo(t, r, 1);
}
MoveOffsets move_quick_glance(float t) {
    static const Rec r[] = {{5, d2r(30), 1.0f, 0.0f, WF_SIN}};
    return combo(t, r, 1);
}
MoveOffsets move_double_take(float t) {
    TransParams a{d2r(30), 0.3f, 0.0f, 4.0f};
    TransParams b{d2r(25), 0.3f, 2.0f, 4.0f};
    MoveOffsets r; r.ori[2] = transient_motion(t, a) - transient_motion(t, b); return r;
}
MoveOffsets move_curious_scan(float t) {
    static const Rec r[] = {
        {5, d2r(30), 0.2f, 0.0f, WF_TRIANGLE},
        {4, d2r(6),  0.4f, 0.0f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_watchful(float t) {
    static const Rec r[] = {{5, d2r(40), 0.125f, 0.0f, WF_TRIANGLE}};  // 慢、大范围、停顿感
    return combo(t, r, 1);
}
MoveOffsets move_shy_glance(float t) {
    static const Rec r[] = {
        {5, d2r(15), 0.5f, 0.0f, WF_SIN},
        {4, d2r(8),  0.5f, 0.0f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_suspicious_look(float t) {
    static const Rec r[] = {
        {5, d2r(20), 0.125f, 0.0f, WF_TRIANGLE},
        {3, d2r(8),  0.25f, 0.25f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_nod_no_no(float t) {
    static const Rec r[] = {{5, d2r(20), 2.0f, 0.0f, WF_SIN}};   // 快摇头说不
    return combo(t, r, 1);
}
MoveOffsets move_peek_left(float t) {
    TransParams p{d2r(35), 0.6f, 0.2f, 0.0f};   // 一次转左并保持
    MoveOffsets r; r.ori[2] = transient_motion(t, p); return r;
}
MoveOffsets move_peek_right(float t) {
    TransParams p{-d2r(35), 0.6f, 0.2f, 0.0f};
    MoveOffsets r; r.ori[2] = transient_motion(t, p); return r;
}
MoveOffsets move_scanning_horizon(float t) {
    static const Rec r[] = {{5, d2r(45), 0.1f, 0.0f, WF_TRIANGLE}};
    return combo(t, r, 1);
}
MoveOffsets move_alert_turn(float t) {
    TransParams p{d2r(40), 0.25f, 0.0f, 0.0f};   // 快速扭头保持
    MoveOffsets r; r.ori[2] = transient_motion(t, p); return r;
}
MoveOffsets move_owl_sweep(float t) {
    static const Rec r[] = {
        {5, d2r(50), 0.25f, 0.0f, WF_TRIANGLE},
        {4, d2r(8),  1.0f,  0.0f, WF_SIN},
    };
    return combo(t, r, 2);
}

// --- 害羞 / 躲闪（combo）---
MoveOffsets move_shy_hide(float t) {
    TransParams pitch{-d2r(12), 0.6f, 0.0f, 0.0f};
    TransParams z{-0.025f, 0.6f, 0.0f, 0.0f};
    static const Rec roll = {3, d2r(8), 0.5f, 0.25f, WF_SIN};
    MoveOffsets r; r.ori[1] = transient_motion(t, pitch); r.pos[2] = transient_motion(t, z);
    return add(r, combo(t, &roll, 1));
}
MoveOffsets move_coy_tuck(float t) {
    static const Rec r[] = {
        {5, d2r(10), 0.5f, 0.0f, WF_SIN},
        {4, d2r(10), 0.5f, 0.0f, WF_SIN},
        {2, -0.015f, 0.5f, 0.0f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_bashful(float t) {
    static const Rec r[] = {
        {3, d2r(10), 1.0f, 0.0f, WF_SIN},
        {4, d2r(6),  0.5f, 0.25f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_shy_peek_back(float t) {
    // 先低头躲，中段抬头偷看，再低头
    const float period = 8.0f;
    float tp = std::fmod(t, period); if (tp < 0) tp += period;
    MoveOffsets r;
    if (tp < 3.0f) { float e = ease_smooth(tp / 3.0f); r.ori[1] = -d2r(15) * e; r.pos[2] = -0.02f * e; }
    else if (tp < 5.0f) { float e = ease_smooth((tp - 3.0f) / 2.0f); r.ori[1] = -d2r(15) + d2r(25) * e; }
    else { float e = ease_smooth((tp - 5.0f) / 3.0f); r.ori[1] = d2r(10) * (1.0f - e); r.pos[2] = -0.02f * e; }
    return r;
}
MoveOffsets move_flinch(float t) {
    TransParams z{-0.03f, 0.15f, 0.0f, 0.0f};
    TransParams p{-d2r(10), 0.15f, 0.0f, 0.0f};
    MoveOffsets r; r.pos[2] = transient_motion(t, z); r.ori[1] = transient_motion(t, p); return r;
}
MoveOffsets move_shy_bounce(float t) {
    static const Rec r[] = {
        {4, d2r(10), 1.5f, 0.0f, WF_SIN},
        {3, d2r(6),  1.5f, 0.25f, WF_SIN},
        {2, 0.012f, 1.5f, 0.0f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_embarrassed(float t) {
    static const Rec r[] = {
        {5, d2r(12), 0.5f, 0.0f, WF_SIN},
        {4, d2r(10), 0.5f, 0.0f, WF_SIN},
        {1, 0.015f, 0.5f, 0.25f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_timid_nod(float t) {
    TransParams n{d2r(8), 0.3f, 0.0f, 2.0f};
    static const Rec y = {5, d2r(8), 0.5f, 0.0f, WF_SIN};
    MoveOffsets r; r.ori[1] = transient_motion(t, n);
    return add(r, combo(t, &y, 1));
}

// --- 藏起来（z 下沉 + 收）---
MoveOffsets move_hide_down(float t) {
    TransParams z{-0.04f, 1.5f, 0.0f, 0.0f};
    TransParams p{-d2r(12), 1.5f, 0.0f, 0.0f};
    MoveOffsets r; r.pos[2] = transient_motion(t, z); r.ori[1] = transient_motion(t, p); return r;
}
MoveOffsets move_duck_down(float t) {
    TransParams z{-0.035f, 0.3f, 0.0f, 0.0f};
    TransParams p{-d2r(15), 0.3f, 0.0f, 0.0f};
    MoveOffsets r; r.pos[2] = transient_motion(t, z); r.ori[1] = transient_motion(t, p); return r;
}
MoveOffsets move_sink_and_peek(float t) {
    const float period = 8.0f;
    float tp = std::fmod(t, period); if (tp < 0) tp += period;
    MoveOffsets r;
    if (tp < 3.0f) { float e = ease_smooth(tp / 3.0f); r.pos[2] = -0.04f * e; r.ori[1] = -d2r(10) * e; }
    else if (tp < 4.5f) { r.pos[2] = -0.04f; float e = ease_smooth((tp - 3.0f) / 1.5f); r.ori[1] = -d2r(10) + d2r(18) * e; }
    else { float e = ease_smooth((tp - 4.5f) / 3.5f); r.pos[2] = -0.04f * (1.0f - e); r.ori[1] = d2r(8) * (1.0f - e); }
    return r;
}
MoveOffsets move_turtle_tuck(float t) {
    TransParams z{-0.04f, 1.0f, 0.0f, 0.0f};
    static const Rec rp[] = {
        {4, d2r(8), 0.25f, 0.0f, WF_SIN},
        {3, d2r(6), 0.25f, 0.25f, WF_SIN},
    };
    MoveOffsets r; r.pos[2] = transient_motion(t, z); return add(r, combo(t, rp, 2));
}
MoveOffsets move_crouch_hide(float t) {
    TransParams z{-0.05f, 2.0f, 0.0f, 0.0f};
    TransParams p{-d2r(18), 2.0f, 0.0f, 0.0f};
    MoveOffsets r; r.pos[2] = transient_motion(t, z); r.ori[1] = transient_motion(t, p); return r;
}
MoveOffsets move_peekaboo_hide(float t) {
    const float period = 8.0f;
    float tp = std::fmod(t, period); if (tp < 0) tp += period;
    MoveOffsets r;
    if (tp < 3.0f) { float e = ease_smooth(tp / 3.0f); r.pos[2] = -0.045f * e; r.ori[1] = -d2r(14) * e; }
    else if (tp < 4.0f) { float e = ease_smooth((tp - 3.0f)); r.pos[2] = -0.045f * (1.0f - ease_smooth(e)); r.ori[1] = d2r(20) * ease_smooth(e); }
    else { float e = ease_smooth((tp - 4.0f) / 4.0f); r.ori[1] = d2r(20) * (1.0f - e); }
    return r;
}
MoveOffsets move_shrink_back(float t) {
    TransParams z{-0.03f, 1.0f, 0.0f, 0.0f};
    TransParams x{-0.02f, 1.0f, 0.0f, 0.0f};
    TransParams p{-d2r(8), 1.0f, 0.0f, 0.0f};
    MoveOffsets r; r.pos[2] = transient_motion(t, z); r.pos[0] = transient_motion(t, x); r.ori[1] = transient_motion(t, p); return r;
}

// --- 转圈 / 螺旋（roll+yaw）---
MoveOffsets move_slow_spin(float t) {
    static const Rec r[] = {{5, d2r(45), 0.08f, 0.0f, WF_TRIANGLE}};
    return combo(t, r, 1);
}
MoveOffsets move_spiral_roll_pitch(float t) {
    static const Rec r[] = {
        {3, d2r(18), 0.125f, 0.0f, WF_SIN},
        {4, d2r(22), 0.25f,  0.25f, WF_SIN},
        {5, d2r(28), 0.5f,   0.5f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_vortex(float t) {
    static const Rec r[] = {
        {5, d2r(30), 0.5f, 0.0f, WF_SIN},
        {3, d2r(20), 0.5f, 0.25f, WF_SIN},
        {2, 0.02f,   1.0f, 0.0f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_corkscrew(float t) {
    static const Rec r[] = {
        {5, d2r(25), 0.5f, 0.0f, WF_TRIANGLE},
        {2, 0.02f,  1.0f, 0.0f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_wobble_spin(float t) {
    static const Rec r[] = {
        {5, d2r(25), 0.25f, 0.0f, WF_SIN},
        {3, d2r(15), 0.5f,  0.0f, WF_TRIANGLE},
    };
    return combo(t, r, 2);
}
MoveOffsets move_helicopter(float t) {
    static const Rec r[] = {{5, d2r(45), 1.0f, 0.0f, WF_SAWTOOTH}};   // 持续单向旋
    return combo(t, r, 1);
}
MoveOffsets move_orbit(float t) {
    static const Rec r[] = {
        {5, d2r(25), 0.25f, 0.0f, WF_SIN},
        {2, 0.02f,  0.25f, 0.25f, WF_SIN},
        {4, d2r(8), 0.5f,  0.0f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_spin_and_recover(float t) {
    TransParams spin{d2r(45), 2.0f, 0.0f, 0.0f};   // 转 2 拍后回正（transient 保持末值需手动回）
    const float period = 4.0f;
    float tp = std::fmod(t, period); if (tp < 0) tp += period;
    MoveOffsets r;
    if (tp < 2.0f) r.ori[2] = transient_motion(t, spin);
    else { float e = ease_smooth((tp - 2.0f) / 2.0f); r.ori[2] = d2r(45) * (1.0f - e); }
    return r;
}
MoveOffsets move_twirl(float t) {
    static const Rec r[] = {
        {5, d2r(40), 0.2f, 0.0f, WF_TRIANGLE},
        {3, d2r(15), 0.4f, 0.25f, WF_SIN},
    };
    return combo(t, r, 2);
}

// --- 跳舞（多轴节奏）---
MoveOffsets move_happy_dance(float t) {
    static const Rec r[] = {
        {4, d2r(15), 1.0f, 0.0f, WF_SIN},
        {3, d2r(12), 0.5f, 0.25f, WF_SIN},
        {2, 0.02f,   1.0f, 0.0f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_groove_bounce(float t) {
    static const Rec r[] = {
        {2, 0.02f, 1.0f / 3.0f, 0.0f, WF_SIN},
        {3, d2r(12), 0.5f, 0.25f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_hip_sway(float t) {
    static const Rec r[] = {
        {1, 0.03f, 0.5f, 0.0f, WF_SIN},
        {3, d2r(12), 0.5f, 0.25f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_bouncy_castle(float t) {
    static const Rec r[] = {
        {2, 0.03f, 1.0f, 0.0f, WF_SQUARE},
        {4, d2r(10), 1.0f, 0.0f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_freestyle(float t) {
    static const Rec r[] = {
        {5, d2r(20), 0.5f, 0.0f, WF_SIN},
        {3, d2r(15), 0.5f, 0.25f, WF_SIN},
        {4, d2r(12), 1.0f, 0.0f, WF_SIN},
        {2, 0.015f, 1.0f, 0.5f, WF_SIN},
    };
    return combo(t, r, 4);
}
MoveOffsets move_robot_dance(float t) {
    static const Rec r[] = {
        {5, d2r(25), 0.5f, 0.0f, WF_SQUARE},
        {4, d2r(20), 0.5f, 0.0f, WF_SQUARE},
    };
    return combo(t, r, 2);
}
MoveOffsets move_disco_point(float t) {
    TransParams y{d2r(20), 0.4f, 0.0f, 1.0f};
    static const Rec p = {4, d2r(12), 1.0f, 0.0f, WF_SQUARE};
    MoveOffsets r; r.ori[2] = transient_motion(t, y);
    return add(r, combo(t, &p, 1));
}
MoveOffsets move_funk_step(float t) {
    static const Rec r[] = {
        {1, 0.025f, 1.0f / 3.0f, 0.0f, WF_SIN},
        {2, 0.02f, 0.5f, 0.25f, WF_SIN},
        {3, d2r(15), 0.5f, 0.25f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_shimmy(float t) {
    static const Rec r[] = {
        {3, d2r(12), 2.0f, 0.0f, WF_SIN},
        {2, 0.015f, 1.0f, 0.0f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_boogie(float t) {
    static const Rec r[] = {
        {4, d2r(12), 0.5f, 0.0f, WF_SIN},
        {5, d2r(20), 0.5f, 0.25f, WF_SIN},
        {3, d2r(12), 0.5f, 0.5f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_twerk_bounce(float t) {
    static const Rec r[] = {
        {2, 0.025f, 2.0f, 0.0f, WF_SIN},
        {4, d2r(10), 2.0f, 0.0f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_salsa(float t) {
    static const Rec r[] = {
        {5, d2r(18), 0.5f, 0.0f, WF_SIN},
        {3, d2r(15), 0.5f, 0.25f, WF_SIN},
        {2, 0.02f,  1.0f, 0.0f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_headbang_fast(float t) {
    static const Rec r[] = {
        {4, d2r(28), 1.5f, 0.0f, WF_SIN},
        {2, 0.02f,   1.5f, 0.1f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_pop_and_lock(float t) {
    static const Rec r[] = {
        {5, d2r(20), 0.25f, 0.0f, WF_SQUARE},
        {3, d2r(20), 0.25f, 0.0f, WF_SQUARE},
    };
    return combo(t, r, 2);
}
MoveOffsets move_wave_dance(float t) {
    static const Rec r[] = {
        {1, 0.03f, 0.25f, 0.0f, WF_SIN},
        {3, d2r(15), 0.5f, 0.25f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_mamba(float t) {
    static const Rec r[] = {
        {5, d2r(20), 0.5f, 0.0f, WF_SIN},
        {4, d2r(15), 0.5f, 0.25f, WF_SIN},
        {2, 0.02f,   1.0f, 0.0f, WF_SIN},
    };
    return combo(t, r, 3);
}

// --- 弹跳（z）---
MoveOffsets move_gentle_bounce(float t) {
    static const Rec r[] = {{2, 0.015f, 0.5f, 0.0f, WF_SIN}};
    return combo(t, r, 1);
}
MoveOffsets move_bounce_and_nod(float t) {
    static const Rec r[] = {
        {2, 0.02f,  0.5f, 0.0f, WF_SIN},
        {4, d2r(12), 0.5f, 0.0f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_spring_up(float t) {
    TransParams z{0.03f, 0.4f, 0.0f, 0.0f};
    MoveOffsets r; r.pos[2] = transient_motion(t, z); return r;
}
MoveOffsets move_pogo(float t) {
    static const Rec r[] = {{2, 0.025f, 2.0f, 0.0f, WF_SQUARE}};
    return combo(t, r, 1);
}
MoveOffsets move_float_bob(float t) {
    static const Rec r[] = {{2, 0.015f, 0.125f, 0.0f, WF_TRIANGLE}};
    return combo(t, r, 1);
}
MoveOffsets move_heartbeat(float t) {
    TransParams b1{0.02f, 0.12f, 0.0f, 1.0f};
    TransParams b2{0.015f, 0.1f, 0.15f, 1.0f};
    MoveOffsets r; r.pos[2] = transient_motion(t, b1) + transient_motion(t, b2); return r;
}
MoveOffsets move_breathe(float t) {
    static const Rec r[] = {{2, 0.012f, 0.08f, 0.0f, WF_SIN}};   // 极慢呼吸
    return combo(t, r, 1);
}

// --- 侧歪（roll）---
MoveOffsets move_head_tilt_slow(float t) {
    static const Rec r[] = {{3, d2r(20), 0.125f, 0.0f, WF_SIN}};
    return combo(t, r, 1);
}
MoveOffsets move_wobble_head(float t) {
    static const Rec r[] = {
        {3, d2r(10), 0.5f, 0.0f, WF_SIN},
        {4, d2r(10), 0.5f, 0.25f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_drunken_sway(float t) {
    static const Rec r[] = {
        {1, 0.025f, 0.125f, 0.0f, WF_TRIANGLE},
        {3, d2r(15), 0.25f, 0.0f, WF_TRIANGLE},
        {4, d2r(8),  0.25f, 0.25f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_off_balance(float t) {
    TransParams roll{d2r(22), 0.5f, 0.0f, 0.0f};
    MoveOffsets r; r.ori[0] = transient_motion(t, roll); return r;
}
MoveOffsets move_lean_left(float t) {
    TransParams roll{d2r(20), 0.6f, 0.2f, 0.0f};
    MoveOffsets r; r.ori[0] = transient_motion(t, roll); return r;
}
MoveOffsets move_lean_right(float t) {
    TransParams roll{-d2r(20), 0.6f, 0.2f, 0.0f};
    MoveOffsets r; r.ori[0] = transient_motion(t, roll); return r;
}
MoveOffsets move_floppy(float t) {
    static const Rec r[] = {
        {3, d2r(12), 0.5f, 0.0f, WF_SIN},
        {5, d2r(12), 0.5f, 0.25f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_swing_low(float t) {
    static const Rec r[] = {{3, d2r(25), 0.125f, 0.0f, WF_SIN}};
    return combo(t, r, 1);
}
MoveOffsets move_zigzag(float t) {
    static const Rec r[] = {{3, d2r(20), 0.25f, 0.0f, WF_SQUARE}};
    return combo(t, r, 1);
}

// --- 情绪表达（bespoke mini-sequences）---
MoveOffsets move_surprised(float t) {
    TransParams z{0.03f, 0.15f, 0.0f, 0.0f};
    TransParams p{d2r(15), 0.15f, 0.0f, 0.0f};
    const float period = 3.0f;
    float tp = std::fmod(t, period); if (tp < 0) tp += period;
    MoveOffsets r; r.pos[2] = transient_motion(t, z); r.ori[1] = transient_motion(t, p);
    if (tp > 1.0f) { float e = ease_smooth((tp - 1.0f) / 2.0f); r.pos[2] *= (1.0f - e); r.ori[1] *= (1.0f - e); }
    return r;
}
MoveOffsets move_thinking(float t) {
    TransParams roll{d2r(15), 1.0f, 0.0f, 0.0f};
    TransParams yaw{d2r(12), 0.6f, 0.5f, 0.0f};
    MoveOffsets r; r.ori[0] = transient_motion(t, roll); r.ori[2] = transient_motion(t, yaw); return r;
}
MoveOffsets move_laughing(float t) {
    TransParams n1{d2r(12), 0.18f, 0.0f, 0.6f};
    TransParams n2{d2r(10), 0.15f, 0.3f, 0.6f};
    TransParams n3{d2r(8),  0.15f, 0.6f, 0.6f};
    MoveOffsets r; r.ori[1] = transient_motion(t, n1) + transient_motion(t, n2) + transient_motion(t, n3);
    return r;
}
MoveOffsets move_sleepy(float t) {
    TransParams p{-d2r(20), 3.0f, 0.5f, 0.0f};
    static const Rec roll = {3, d2r(8), 0.125f, 0.0f, WF_SIN};
    MoveOffsets r; r.ori[1] = transient_motion(t, p); return add(r, combo(t, &roll, 1));
}
MoveOffsets move_alert_gaze(float t) {
    TransParams yaw{d2r(30), 0.2f, 0.0f, 0.0f};
    TransParams pitch{d2r(8), 0.2f, 0.0f, 0.0f};
    MoveOffsets r; r.ori[2] = transient_motion(t, yaw); r.ori[1] = transient_motion(t, pitch); return r;
}
MoveOffsets move_confused(float t) {
    static const Rec r[] = {
        {3, d2r(12), 0.25f, 0.0f, WF_TRIANGLE},
        {5, d2r(15), 0.5f,  0.5f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_happy_bounce(float t) {
    static const Rec r[] = {
        {2, 0.02f,   1.0f, 0.0f, WF_SIN},
        {4, d2r(12), 1.0f, 0.0f, WF_SIN},
        {3, d2r(8),  1.0f, 0.25f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_sad_droop(float t) {
    TransParams p{-d2r(22), 2.5f, 0.3f, 0.0f};
    TransParams r2{d2r(10), 2.5f, 0.3f, 0.0f};
    MoveOffsets r; r.ori[1] = transient_motion(t, p); r.ori[0] = transient_motion(t, r2); return r;
}
MoveOffsets move_angry_shake(float t) {
    static const Rec r[] = {
        {5, d2r(15), 3.0f, 0.0f, WF_SIN},
        {4, d2r(10), 3.0f, 0.0f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_bored_sag(float t) {
    TransParams p{-d2r(15), 2.0f, 0.0f, 0.0f};
    static const Rec roll = {3, d2r(6), 0.25f, 0.0f, WF_SIN};
    MoveOffsets r; r.ori[1] = transient_motion(t, p); return add(r, combo(t, &roll, 1));
}
MoveOffsets move_curious_lean(float t) {
    TransParams yaw{d2r(20), 0.5f, 0.0f, 0.0f};
    TransParams pitch{d2r(10), 0.5f, 0.0f, 0.0f};
    TransParams x{0.02f, 0.5f, 0.0f, 0.0f};
    MoveOffsets r; r.ori[2] = transient_motion(t, yaw); r.ori[1] = transient_motion(t, pitch); r.pos[0] = transient_motion(t, x); return r;
}
MoveOffsets move_scared_cower(float t) {
    TransParams z{-0.035f, 0.25f, 0.0f, 0.0f};
    TransParams p{-d2r(18), 0.25f, 0.0f, 0.0f};
    static const Rec roll = {3, d2r(10), 0.5f, 0.0f, WF_SIN};
    MoveOffsets r; r.pos[2] = transient_motion(t, z); r.ori[1] = transient_motion(t, p); return add(r, combo(t, &roll, 1));
}
MoveOffsets move_excited_wiggle(float t) {
    static const Rec r[] = {
        {3, d2r(12), 2.0f, 0.0f, WF_SIN},
        {5, d2r(15), 2.0f, 0.25f, WF_SIN},
        {2, 0.02f,   2.0f, 0.0f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_proud_lift(float t) {
    TransParams z{0.025f, 1.0f, 0.0f, 0.0f};
    TransParams p{d2r(15), 1.0f, 0.0f, 0.0f};
    MoveOffsets r; r.pos[2] = transient_motion(t, z); r.ori[1] = transient_motion(t, p); return r;
}
MoveOffsets move_shy_blush(float t) {
    static const Rec recs[] = {
        {3, d2r(10), 1.0f, 0.0f, WF_SIN},
        {4, d2r(8),  0.5f, 0.25f, WF_SIN},
    };
    TransParams nod{d2r(6), 0.2f, 0.5f, 1.5f};
    MoveOffsets r = combo(t, recs, 2); r.ori[1] += transient_motion(t, nod); return r;
}
MoveOffsets move_drowsy(float t) {
    static const Rec r[] = {
        {3, d2r(10), 0.125f, 0.0f, WF_SIN},
        {4, d2r(12), 0.0625f, 0.0f, WF_SIN},
    };
    return combo(t, r, 2);
}
MoveOffsets move_flirt_flip(float t) {
    static const Rec r[] = {
        {5, d2r(20), 0.5f, 0.0f, WF_SIN},
        {3, d2r(15), 0.5f, 0.25f, WF_SIN},
        {4, d2r(10), 0.5f, 0.0f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_sassy_swing(float t) {
    static const Rec r[] = {
        {3, d2r(15), 0.5f, 0.0f, WF_SIN},
        {5, d2r(18), 0.5f, 0.25f, WF_SIN},
        {2, 0.02f,   1.0f, 0.0f, WF_SIN},
    };
    return combo(t, r, 3);
}
MoveOffsets move_wave_hello(float t) {
    static const Rec r[] = {
        {5, d2r(18), 0.5f, 0.0f, WF_SIN},
        {3, d2r(12), 0.5f, 0.25f, WF_SIN},
    };
    return combo(t, r, 2);
}

// ───────────────────────── AVAILABLE_MOVES 表 ─────────────────────────
const MoveDef kAvailableMoves[] = {
    {"simple_nod",            move_simple_nod,            4},
    {"head_tilt_roll",        move_head_tilt_roll,        4},
    {"side_to_side_sway",     move_side_to_side_sway,     4},
    {"dizzy_spin",            move_dizzy_spin,            4},
    {"stumble_and_recover",   move_stumble_and_recover,   4},
    {"headbanger_combo",      move_headbanger_combo,      4},
    {"interwoven_spirals",    move_interwoven_spirals,     8},
    {"sharp_side_tilt",       move_sharp_side_tilt,       6},
    {"side_peekaboo",         move_side_peekaboo,        10},
    {"yeah_nod",              move_yeah_nod,              4},
    {"uh_huh_tilt",           move_uh_huh_tilt,           4},
    {"neck_recoil",           move_neck_recoil,           4},
    {"chin_lead",             move_chin_lead,            4},
    {"groovy_sway_and_roll",  move_groovy_sway_and_roll,  4},
    {"chicken_peck",          move_chicken_peck,          4},
    {"side_glance_flick",     move_side_glance_flick,     4},
    {"polyrhythm_combo",      move_polyrhythm_combo,      6},
    {"grid_snap",             move_grid_snap,            4},
    {"pendulum_swing",        move_pendulum_swing,        4},
    {"jackson_square",        move_jackson_square,       10},
    // --- 点头/低头 ---
    {"slow_lower_head",       move_slow_lower_head,       4},
    {"gentle_nod",            move_gentle_nod,            4},
    {"double_nod",            move_double_nod,            4},
    {"deep_bow",              move_deep_bow,               4},
    {"yes_yes",               move_yes_yes,                4},
    {"sleepy_nod",            move_sleepy_nod,             8},
    {"shy_nod",               move_shy_nod,                4},
    {"ponder_nod",            move_ponder_nod,             6},
    {"respect_bow",           move_respect_bow,            6},
    {"tuck_chin",             move_tuck_chin,              8},
    {"nod_and_tilt",          move_nod_and_tilt,           4},
    {"eager_nod",             move_eager_nod,              4},
    // --- 左右看/摇头 ---
    {"look_left_right",       move_look_left_right,       6},
    {"quick_glance",          move_quick_glance,          4},
    {"double_take",           move_double_take,           8},
    {"curious_scan",          move_curious_scan,          6},
    {"watchful",              move_watchful,               8},
    {"shy_glance",            move_shy_glance,            4},
    {"suspicious_look",       move_suspicious_look,       8},
    {"nod_no_no",             move_nod_no_no,             4},
    {"peek_left",             move_peek_left,              4},
    {"peek_right",            move_peek_right,             4},
    {"scanning_horizon",      move_scanning_horizon,      8},
    {"alert_turn",            move_alert_turn,             4},
    {"owl_sweep",             move_owl_sweep,              6},
    // --- 害羞/躲闪 ---
    {"shy_hide",              move_shy_hide,               6},
    {"coy_tuck",              move_coy_tuck,               4},
    {"bashful",               move_bashful,                 4},
    {"shy_peek_back",         move_shy_peek_back,          8},
    {"flinch",                move_flinch,                  4},
    {"shy_bounce",            move_shy_bounce,              4},
    {"embarrassed",           move_embarrassed,            4},
    {"timid_nod",             move_timid_nod,               4},
    // --- 藏起来 ---
    {"hide_down",             move_hide_down,              6},
    {"duck_down",             move_duck_down,               4},
    {"sink_and_peek",         move_sink_and_peek,          8},
    {"turtle_tuck",          move_turtle_tuck,             6},
    {"crouch_hide",           move_crouch_hide,            8},
    {"peekaboo_hide",         move_peekaboo_hide,          8},
    {"shrink_back",           move_shrink_back,             6},
    // --- 转圈/螺旋 ---
    {"slow_spin",             move_slow_spin,              8},
    {"spiral_roll_pitch",     move_spiral_roll_pitch,      8},
    {"vortex",                move_vortex,                  4},
    {"corkscrew",             move_corkscrew,               4},
    {"wobble_spin",           move_wobble_spin,             4},
    {"helicopter",            move_helicopter,              4},
    {"orbit",                 move_orbit,                    4},
    {"spin_and_recover",      move_spin_and_recover,        4},
    {"twirl",                 move_twirl,                    6},
    // --- 跳舞 ---
    {"happy_dance",           move_happy_dance,             4},
    {"groove_bounce",         move_groove_bounce,           6},
    {"hip_sway",              move_hip_sway,                4},
    {"bouncy_castle",         move_bouncy_castle,           4},
    {"freestyle",             move_freestyle,               6},
    {"robot_dance",           move_robot_dance,             4},
    {"disco_point",           move_disco_point,             4},
    {"funk_step",             move_funk_step,               6},
    {"shimmy",                move_shimmy,                   4},
    {"boogie",                move_boogie,                   4},
    {"twerk_bounce",          move_twerk_bounce,            4},
    {"salsa",                 move_salsa,                    4},
    {"headbang_fast",         move_headbang_fast,            4},
    {"pop_and_lock",          move_pop_and_lock,            4},
    {"wave_dance",            move_wave_dance,               6},
    {"mamba",                 move_mamba,                    4},
    // --- 弹跳 ---
    {"gentle_bounce",         move_gentle_bounce,           4},
    {"bounce_and_nod",        move_bounce_and_nod,          4},
    {"spring_up",             move_spring_up,               4},
    {"pogo",                  move_pogo,                     4},
    {"float_bob",             move_float_bob,                8},
    {"heartbeat",             move_heartbeat,                4},
    {"breathe",               move_breathe,                  8},
    // --- 侧歪 ---
    {"head_tilt_slow",        move_head_tilt_slow,           8},
    {"wobble_head",           move_wobble_head,              4},
    {"drunken_sway",          move_drunken_sway,            8},
    {"off_balance",           move_off_balance,             4},
    {"lean_left",             move_lean_left,               4},
    {"lean_right",            move_lean_right,               4},
    {"floppy",                move_floppy,                   4},
    {"swing_low",             move_swing_low,                8},
    {"zigzag",                move_zigzag,                   4},
    // --- 情绪 ---
    {"surprised",             move_surprised,                4},
    {"thinking",              move_thinking,                 6},
    {"laughing",              move_laughing,                 4},
    {"sleepy",                move_sleepy,                   6},
    {"alert_gaze",            move_alert_gaze,               4},
    {"confused",              move_confused,                 6},
    {"happy_bounce",          move_happy_bounce,             4},
    {"sad_droop",             move_sad_droop,                6},
    {"angry_shake",           move_angry_shake,               4},
    {"bored_sag",             move_bored_sag,                6},
    {"curious_lean",          move_curious_lean,             4},
    {"scared_cower",          move_scared_cower,             4},
    {"excited_wiggle",        move_excited_wiggle,           4},
    {"proud_lift",            move_proud_lift,               4},
    {"shy_blush",             move_shy_blush,                6},
    {"drowsy",                move_drowsy,                    8},
    {"flirt_flip",            move_flirt_flip,               4},
    {"sassy_swing",           move_sassy_swing,              4},
    {"wave_hello",             move_wave_hello,                4},
};
const int kNumMoves = (int)(sizeof(kAvailableMoves) / sizeof(kAvailableMoves[0]));

}  // namespace reachy
