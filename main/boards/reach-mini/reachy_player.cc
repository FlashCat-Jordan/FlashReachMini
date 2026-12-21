// SPDX-License-Identifier: CC-BY-NC-SA-4.0
#include "reachy_player.h"

#include <cmath>
#include <cstring>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "settings.h"

#define TAG "ReachyPlayer"

static constexpr float kRad2Deg = 180.0f / 3.14159265358979323846f;

ReachyPlayer::ReachyPlayer(ServoChannel* servos, const ReachyStewartConfig& cfg)
    : servos_(servos), cfg_(cfg) {
    for (int k = 0; k < 6; k++) {
        center_deg_[k] = cfg.default_center_deg[k];
        trim_[k] = 0;
    }
}

void ReachyPlayer::SetTrims(const int trim[6]) {
    for (int k = 0; k < 6; k++) trim_[k] = trim[k];
}

void ReachyPlayer::LoadZeroFromNvs() {
    Settings settings("reachy_zero", false);
    bool has = false;
    for (int k = 0; k < 6; k++) {
        char key[8];
        snprintf(key, sizeof(key), "s%d", k + 1);
        int v = settings.GetInt(key, -1000);
        if (v != -1000) {
            center_deg_[k] = (float)v;
            has = true;
        } else {
            center_deg_[k] = cfg_.default_center_deg[k];
        }
    }
    ESP_LOGI(TAG, "零位从NVS加载: %s", has ? "ok" : "无记录,用默认");
}

void ReachyPlayer::SaveCurrentAsZero() {
    Settings settings("reachy_zero", true);
    for (int k = 0; k < 6; k++) {
        int idx = cfg_.servo_index[k];
        int pos = servos_[idx].GetPosition();
        center_deg_[k] = (float)pos;
        char key[8];
        snprintf(key, sizeof(key), "s%d", k + 1);
        settings.SetInt(key, pos);
    }
    ESP_LOGI(TAG, "已把当前舵机读数存为零位: %.0f %.0f %.0f %.0f %.0f %.0f",
             center_deg_[0], center_deg_[1], center_deg_[2],
             center_deg_[3], center_deg_[4], center_deg_[5]);
}

const reachy::BakedMove* ReachyPlayer::FindMove(const char* name) {
    for (int i = 0; i < reachy::kBakedMoveCount; i++) {
        if (strcmp(reachy::kBakedMoves[i].name, name) == 0) return &reachy::kBakedMoves[i];
    }
    return nullptr;
}

const reachy::BakedUserMove* ReachyPlayer::FindUserMove(const char* name) {
    for (int i = 0; i < reachy::kBakedUserMoveCount; i++) {
        if (strcmp(reachy::kBakedUserMoves[i].name, name) == 0) return &reachy::kBakedUserMoves[i];
    }
    return nullptr;
}

void ReachyPlayer::ApplyDelta(const int16_t delta_mrad[6]) {
    for (int k = 0; k < 6; k++) {
        float rad = delta_mrad[k] / 1000.0f;
        float deg = center_deg_[k] + cfg_.gain[k] * rad + (float)trim_[k];
        if (deg < 0.0f) deg = 0.0f;
        if (deg > 180.0f) deg = 180.0f;
        int idx = cfg_.servo_index[k];
        servos_[idx].SetPosition((int)deg);
    }
}

// 用户录制动作：直接按下发绝对角度，不做 center/gain 换算（录制值已是 0-180 绝对度）。
// ServoChannel::SetPosition 内部仍叠加 trim 并施加 700°/s 限速，与录制时滑块下发行为一致。
void ReachyPlayer::ApplyRaw(const int16_t deg[6]) {
    for (int k = 0; k < 6; k++) {
        int v = deg[k];
        if (v < 0) v = 0;
        if (v > 180) v = 180;
        int idx = cfg_.servo_index[k];
        servos_[idx].SetPosition(v);
    }
}

void ReachyPlayer::Home() {
    int16_t zero[6] = {0, 0, 0, 0, 0, 0};
    ApplyDelta(zero);
}

bool ReachyPlayer::Play(const char* move_name, int cycles, int bpm, const volatile bool* stop_flag) {
    const reachy::BakedMove* move = FindMove(move_name);
    if (move == nullptr) {
        ESP_LOGE(TAG, "未知动作: %s", move_name);
        return false;
    }
    if (cycles < 1) cycles = 1;
    if (bpm < 60) bpm = 60;
    if (bpm > 180) bpm = 180;

    // 每个样本的时长 = (60/bpm)/samples_per_beat 秒
    float sample_sec = (60.0f / (float)bpm) / reachy::kSamplesPerBeat;
    int sample_ms = (int)(sample_sec * 1000.0f + 0.5f);
    if (sample_ms < 5) sample_ms = 5;

    ESP_LOGI(TAG, "播放 %s x%d @ %dbpm (%dms/样本, %d 样本/轮)",
             move_name, cycles, bpm, sample_ms, move->num_samples);

    int total = move->num_samples * cycles;
    for (int i = 0; i < total; i++) {
        if (stop_flag && *stop_flag) break;
        int idx = i % move->num_samples;
        ApplyDelta(move->samples + idx * 6);
        vTaskDelay(pdMS_TO_TICKS(sample_ms));
    }
    // 结束回中立
    Home();
    vTaskDelay(pdMS_TO_TICKS(200));
    return true;
}

bool ReachyPlayer::PlayUserMove(const char* move_name, int cycles, const volatile bool* stop_flag) {
    const reachy::BakedUserMove* move = FindUserMove(move_name);
    if (move == nullptr) {
        ESP_LOGE(TAG, "未知用户动作: %s", move_name);
        return false;
    }
    if (move->num_samples <= 0) {
        ESP_LOGE(TAG, "用户动作 %s 无采样", move_name);
        return false;
    }
    if (cycles < 1) cycles = 1;

    int sample_ms = reachy::kUserSampleMs;
    ESP_LOGI(TAG, "播放用户动作 %s x%d (%dms/样本, %d 样本/轮)",
             move_name, cycles, sample_ms, move->num_samples);

    int total = move->num_samples * cycles;
    for (int i = 0; i < total; i++) {
        if (stop_flag && *stop_flag) break;
        int idx = i % move->num_samples;
        ApplyRaw(move->samples + idx * 6);
        vTaskDelay(pdMS_TO_TICKS(sample_ms));
    }
    // 结束回中立
    Home();
    vTaskDelay(pdMS_TO_TICKS(200));
    return true;
}
