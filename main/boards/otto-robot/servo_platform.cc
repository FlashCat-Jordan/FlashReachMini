// SPDX-License-Identifier: CC-BY-NC-SA-4.0
#include "servo_platform.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {

constexpr float kPi = 3.14159265358979323846f;

uint32_t NowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000ULL); }

}  // namespace

ServoPlatform::ServoPlatform() {
    for (int i = 0; i < SERVO_COUNT; i++) {
        pins_[i] = -1;
    }
}

ServoPlatform::~ServoPlatform() { DetachAll(); }

void ServoPlatform::Init(int s1, int s2, int s3, int s4, int s5, int s6) {
    pins_[0] = s1;
    pins_[1] = s2;
    pins_[2] = s3;
    pins_[3] = s4;
    pins_[4] = s5;
    pins_[5] = s6;
    SetTrims(0, 0, 0, 0, 0, 0);
    AttachAll();
    SetRateLimit(SERVO_LIMIT_DEFAULT);
}

void ServoPlatform::AttachAll() {
    for (int i = 0; i < SERVO_COUNT; i++) {
        if (channel_present(i)) {
            channels_[i].Attach(pins_[i]);
        }
    }
}

void ServoPlatform::DetachAll() {
    for (int i = 0; i < SERVO_COUNT; i++) {
        channels_[i].Detach();
    }
}

void ServoPlatform::SetTrims(int t1, int t2, int t3, int t4, int t5, int t6) {
    const int trims[SERVO_COUNT] = {t1, t2, t3, t4, t5, t6};
    for (int i = 0; i < SERVO_COUNT; i++) {
        channels_[i].SetTrim(trims[i]);
    }
}

void ServoPlatform::SetRateLimit(int degrees_per_second) {
    for (int i = 0; i < SERVO_COUNT; i++) {
        channels_[i].SetRateLimit(degrees_per_second);
    }
}

void ServoPlatform::DisableRateLimit() {
    for (int i = 0; i < SERVO_COUNT; i++) {
        channels_[i].DisableRateLimit();
    }
}

void ServoPlatform::MoveTo(uint32_t duration_ms, const int targets[SERVO_COUNT]) {
    int start[SERVO_COUNT];
    for (int i = 0; i < SERVO_COUNT; i++) {
        start[i] = channel_present(i) ? channels_[i].GetPosition() : 0;
    }

    if (duration_ms > 10) {
        const uint32_t t0 = NowMs();
        while (true) {
            const uint32_t elapsed = NowMs() - t0;
            const float t = std::min(1.0f, static_cast<float>(elapsed) / static_cast<float>(duration_ms));
            const float eased = (1.0f - std::cos(kPi * t)) * 0.5f;
            for (int i = 0; i < SERVO_COUNT; i++) {
                if (!channel_present(i)) continue;
                const int pos = start[i] + static_cast<int>((targets[i] - start[i]) * eased);
                channels_[i].SetPosition(pos);
            }
            if (elapsed >= duration_ms) break;
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    } else {
        for (int i = 0; i < SERVO_COUNT; i++) {
            if (channel_present(i)) channels_[i].SetPosition(targets[i]);
        }
        vTaskDelay(pdMS_TO_TICKS(duration_ms));
    }

    // 收尾：保证每路都到达目标（限速器可能让最后一帧还没到位）。
    for (int attempt = 0; attempt < 10; attempt++) {
        bool pending = false;
        for (int i = 0; i < SERVO_COUNT; i++) {
            if (channel_present(i) && channels_[i].GetPosition() != targets[i]) {
                pending = true;
                break;
            }
        }
        if (!pending) break;
        for (int i = 0; i < SERVO_COUNT; i++) {
            if (channel_present(i)) channels_[i].SetPosition(targets[i]);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void ServoPlatform::Oscillate(const int amplitude[SERVO_COUNT], const int center[SERVO_COUNT],
                              int period_ms, const float phase_rad[SERVO_COUNT], float cycles) {
    if (cycles <= 0.0f) {
        return;
    }
    if (period_ms < 100) period_ms = 100;
    if (period_ms > 3000) period_ms = 3000;

    const uint32_t total_ms = static_cast<uint32_t>(std::lround(period_ms * cycles));
    const uint32_t t0 = NowMs();
    uint32_t next_sample = t0;

    while (true) {
        const uint32_t now = NowMs();
        const uint32_t elapsed = now - t0;
        if (elapsed >= total_ms) {
            break;
        }
        if (now >= next_sample) {
            for (int i = 0; i < SERVO_COUNT; i++) {
                if (!channel_present(i)) continue;
                const float phase = 2.0f * kPi * static_cast<float>(elapsed) /
                                        static_cast<float>(period_ms) +
                                    phase_rad[i];
                const int target = static_cast<int>(
                    std::lround(static_cast<float>(center[i]) +
                                static_cast<float>(amplitude[i]) * std::sin(phase)));
                channels_[i].SetPosition(target);
            }
            next_sample += 30;
            if (next_sample < now) next_sample = now + 30;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    vTaskDelay(pdMS_TO_TICKS(10));
}
