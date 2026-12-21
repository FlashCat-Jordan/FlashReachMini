// SPDX-License-Identifier: CC-BY-NC-SA-4.0
#include "reachy_eye.h"

#include <cmath>
#include <cstring>

#include "esp_log.h"

#define TAG "ReachyEye"
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void ReachyEye::Create(lv_obj_t* parent, int screen_size) {
    parent_ = parent;
    screen_ = screen_size;
    sclera_size_ = screen_ * 2 / 3;          // 160
    iris_size_ = sclera_size_ * 45 / 100;   // 72
    pupil_size_ = sclera_size_ * 21 / 100;  // ~34
    int s = (screen_ - sclera_size_) / 2;   // 40：巩膜左上角

    // 巩膜：白色圆，clip 子对象到圆形
    sclera_ = lv_obj_create(parent_);
    lv_obj_set_size(sclera_, sclera_size_, sclera_size_);
    lv_obj_set_pos(sclera_, s, s);
    lv_obj_set_style_radius(sclera_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(sclera_, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(sclera_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(sclera_, 0, 0);
    lv_obj_set_style_pad_all(sclera_, 0, 0);
    lv_obj_set_style_clip_corner(sclera_, true, 0);
    lv_obj_clear_flag(sclera_, LV_OBJ_FLAG_SCROLLABLE);

    // 虹膜：蓝色圆，巩膜子对象（移动它 = 视线），居中
    iris_ = lv_obj_create(sclera_);
    lv_obj_set_size(iris_, iris_size_, iris_size_);
    lv_obj_set_style_radius(iris_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(iris_, lv_color_hex(0x3B82F6), 0);
    lv_obj_set_style_bg_opa(iris_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(iris_, 0, 0);
    lv_obj_set_style_pad_all(iris_, 0, 0);
    lv_obj_clear_flag(iris_, LV_OBJ_FLAG_SCROLLABLE);
    ApplyGaze();

    // 瞳孔：黑色圆，虹膜子对象，居中
    pupil_ = lv_obj_create(iris_);
    int pc = (iris_size_ - pupil_size_) / 2;
    lv_obj_set_size(pupil_, pupil_size_, pupil_size_);
    lv_obj_set_pos(pupil_, pc, pc);
    lv_obj_set_style_radius(pupil_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(pupil_, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(pupil_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(pupil_, 0, 0);
    lv_obj_clear_flag(pupil_, LV_OBJ_FLAG_SCROLLABLE);

    // 上下眼皮：黑色矩形，巩膜子对象（被 clip 成圆内），高度变化 = 眨眼
    BuildLid(&upper_lid_, 0);
    BuildLid(&lower_lid_, sclera_size_);  // 起始贴底边（h=0 不可见）

    // 眼下三点状态指示：巩膜下方(y≈210)，白色圆点。聆听=呼吸，说话=波动，待机=隐藏。
    // 屏幕圆外区域可见（聊天文本亦在此处显示），故放在巩膜正下方。
    for (int i = 0; i < 3; ++i) {
        dots_[i] = lv_obj_create(parent_);
        lv_obj_set_size(dots_[i], 10, 10);
        int cx = 120 + (i - 1) * 22;  // 98 / 120 / 142
        lv_obj_set_pos(dots_[i], cx - 5, 205);  // 圆心 y≈210
        lv_obj_set_style_radius(dots_[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(dots_[i], lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_bg_opa(dots_[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(dots_[i], 0, 0);
        lv_obj_set_style_pad_all(dots_[i], 0, 0);
        lv_obj_clear_flag(dots_[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(dots_[i], LV_OBJ_FLAG_HIDDEN);  // 默认隐藏（待机）
    }

    next_blink_ = lv_tick_get() + 2000;
    ESP_LOGI(TAG, "单眼创建完成：屏%d 巩膜%d 虹膜%d 瞳孔%d", screen_, sclera_size_,
             iris_size_, pupil_size_);
}

void ReachyEye::BuildLid(lv_obj_t** lid, int y_base) {
    *lid = lv_obj_create(sclera_);
    lv_obj_set_size(*lid, sclera_size_, 0);  // 起始高度 0（睁开）
    lv_obj_set_pos(*lid, 0, y_base);
    lv_obj_set_style_radius(*lid, 0, 0);
    lv_obj_set_style_bg_color(*lid, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(*lid, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(*lid, 0, 0);
    lv_obj_set_style_pad_all(*lid, 0, 0);
    lv_obj_clear_flag(*lid, LV_OBJ_FLAG_SCROLLABLE);
}

void ReachyEye::SetStatus(const char* status) {
    if (!status) return;
    strncpy(status_, status, sizeof(status_) - 1);
    status_[sizeof(status_) - 1] = '\0';
}

void ReachyEye::ScheduleBlink(uint32_t now) {
    uint32_t base;
    if (strcmp(status_, "listening") == 0)
        base = 2600;
    else if (strcmp(status_, "speaking") == 0)
        base = 1700;
    else if (strcmp(status_, "connecting") == 0)
        base = 3000;
    else
        base = 3500;  // standby / idle
    // 用 tick 取模做一点伪随机抖动（0..1199ms）
    uint32_t jitter = now % 1200;
    next_blink_ = now + base + jitter;
}

void ReachyEye::UpdateBlink(uint32_t now) {
    if (blink_end_ == 0) {
        // 空闲：到点触发一次眨眼
        if (now >= next_blink_) blink_end_ = now + 160;
        return;
    }
    // 正在眨眼：0..160ms，p=0/1 睁开，p=0.5 闭合
    if (now >= blink_end_) {
        // 结束：完全睁开
        lv_obj_set_size(upper_lid_, sclera_size_, 0);
        lv_obj_set_pos(upper_lid_, 0, 0);
        lv_obj_set_size(lower_lid_, sclera_size_, 0);
        lv_obj_set_pos(lower_lid_, 0, sclera_size_);
        blink_end_ = 0;
        ScheduleBlink(now);
        return;
    }
    uint32_t elapsed = blink_end_ - now;        // 剩余 ms
    float p = 1.0f - (float)elapsed / 160.0f;    // 0→1
    if (p < 0.0f) p = 0.0f;
    if (p > 1.0f) p = 1.0f;
    // 三角：p=0.5 时 h 最大(80)
    float h = (float)(sclera_size_ / 2) * (1.0f - fabsf(1.0f - 2.0f * p));
    int ih = (int)(h + 0.5f);
    lv_obj_set_size(upper_lid_, sclera_size_, ih);
    lv_obj_set_pos(upper_lid_, 0, 0);
    lv_obj_set_size(lower_lid_, sclera_size_, ih);
    lv_obj_set_pos(lower_lid_, 0, sclera_size_ - ih);
}

void ReachyEye::UpdateGaze(uint32_t now) {
    float t = (float)now;
    if (strcmp(status_, "connecting") == 0) {
        gaze_x_ = sinf(t * 0.0028f) * 20.0f;
        gaze_y_ = sinf(t * 0.0004f) * 4.0f;
    } else if (strcmp(status_, "listening") == 0) {
        gaze_x_ = sinf(t * 0.0018f) * 6.0f;
        gaze_y_ = sinf(t * 0.0014f) * 4.0f;
    } else if (strcmp(status_, "speaking") == 0) {
        gaze_x_ = sinf(t * 0.0009f) * 5.0f;
        gaze_y_ = -fabsf(sinf(t * 0.013f)) * 4.0f - sinf(t * 0.005f) * 2.0f;
    } else {  // standby / idle：慢漂移环视
        gaze_x_ = sinf(t * 0.0007f) * 16.0f;
        gaze_y_ = sinf(t * 0.00045f) * 9.0f;
    }
}

void ReachyEye::ApplyGaze() {
    if (!iris_) return;
    int base = (sclera_size_ - iris_size_) / 2;  // 44
    int gx = (int)(gaze_x_ + 0.5f);
    int gy = (int)(gaze_y_ + 0.5f);
    lv_obj_set_pos(iris_, base + gx, base + gy);
}

void ReachyEye::UpdateDots(uint32_t now) {
    if (!dots_[0]) return;
    bool speaking = (strcmp(status_, "speaking") == 0);
    bool listening = (strcmp(status_, "listening") == 0);
    // 待机/连接/其它：隐藏三点。
    if (!speaking && !listening) {
        for (int i = 0; i < 3; ++i)
            lv_obj_add_flag(dots_[i], LV_OBJ_FLAG_HIDDEN);
        return;
    }
    for (int i = 0; i < 3; ++i)
        lv_obj_clear_flag(dots_[i], LV_OBJ_FLAG_HIDDEN);
    float t = (float)now;
    for (int i = 0; i < 3; ++i) {
        float phase = (float)i * 1.05f;  // ~120° 错相
        int cx = 120 + (i - 1) * 22;     // 98 / 120 / 142
        if (speaking) {
            // 上下波动：0..1 → 0..-5px（向上抬），形成打字机三点跳动
            float v = 0.5f + 0.5f * sinf(t * 0.006f + phase);
            int yoff = -(int)(5.0f * v + 0.5f);
            lv_obj_set_pos(dots_[i], cx - 5, 205 + yoff);
            lv_obj_set_style_bg_opa(dots_[i], LV_OPA_COVER, 0);
        } else {  // listening：缓慢呼吸，透明度顺序起伏
            float v = 0.5f + 0.5f * sinf(t * 0.0035f + phase);
            lv_opa_t opa = (lv_opa_t)(90 + (int)(165.0f * v));
            lv_obj_set_style_bg_opa(dots_[i], opa, 0);
            lv_obj_set_pos(dots_[i], cx - 5, 205);
        }
    }
}

void ReachyEye::Tick() {
    if (!sclera_) return;
    uint32_t now = lv_tick_get();
    UpdateGaze(now);
    ApplyGaze();
    UpdateBlink(now);
    UpdateDots(now);
}
