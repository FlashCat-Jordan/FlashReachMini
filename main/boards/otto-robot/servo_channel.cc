// SPDX-License-Identifier: CC-BY-NC-SA-4.0
#include "servo_channel.h"

#include <algorithm>
#include <cstdlib>

#include "esp_err.h"
#include "esp_timer.h"

namespace {

constexpr uint32_t kPwmFreqHz = 50;
constexpr ledc_timer_bit_t kPwmResolution = LEDC_TIMER_13_BIT;
constexpr uint32_t kPwmPeriodUs = 20000;
constexpr uint32_t kMinPulseUs = 500;
constexpr uint32_t kMaxPulseUs = 2500;
constexpr int kServoMinDeg = 0;
constexpr int kServoMaxDeg = 180;

uint32_t NowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000ULL); }

// 通道 0 被摄像头 XCLK / LCD 背光占用；舵机使用通道 2–7。
ledc_channel_t AllocateChannel() {
    static int next = 2;
    int ch = next;
    next = (next >= 7) ? 2 : next + 1;
    return static_cast<ledc_channel_t>(ch);
}

}  // namespace

ServoChannel::~ServoChannel() { Detach(); }

void ServoChannel::Attach(int pin) {
    if (attached_) {
        Detach();
    }
    if (pin < 0) {
        return;
    }

    pin_ = pin;
    channel_ = AllocateChannel();

    const ledc_timer_config_t timer_cfg = {
        .speed_mode = speed_mode_,
        .duty_resolution = kPwmResolution,
        .timer_num = LEDC_TIMER_1,
        .freq_hz = kPwmFreqHz,
        .clk_cfg = LEDC_AUTO_CLK,
        .deconfigure = false,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer_cfg));

    const ledc_channel_config_t channel_cfg = {
        .gpio_num = pin_,
        .speed_mode = speed_mode_,
        .channel = channel_,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_1,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel_cfg));

    attached_ = true;
    last_write_ms_ = NowMs();
}

void ServoChannel::Detach() {
    if (!attached_) {
        return;
    }
    ESP_ERROR_CHECK(ledc_stop(speed_mode_, channel_, 0));
    attached_ = false;
}

void ServoChannel::SetPosition(int degrees) { Write(degrees); }

uint32_t ServoChannel::AngleToDuty(int angle) const {
    const int clamped = std::min(std::max(angle, kServoMinDeg), kServoMaxDeg);
    const uint32_t pulse_us =
        kMinPulseUs + (kMaxPulseUs - kMinPulseUs) * static_cast<uint32_t>(clamped) / 180u;
    return pulse_us * ((1u << 13) - 1u) / kPwmPeriodUs;
}

void ServoChannel::Write(int degrees) {
    if (!attached_) {
        return;
    }

    const int target = std::min(std::max(degrees, kServoMinDeg), kServoMaxDeg);
    const uint32_t now = NowMs();

    if (rate_limit_dps_ > 0) {
        const uint32_t elapsed_ms = now - last_write_ms_;
        const int max_step = std::max(1, static_cast<int>(elapsed_ms * rate_limit_dps_ / 1000));
        const int delta = target - position_deg_;
        if (std::abs(delta) > max_step) {
            position_deg_ += (delta > 0) ? max_step : -max_step;
        } else {
            position_deg_ = target;
        }
    } else {
        position_deg_ = target;
    }
    last_write_ms_ = now;

    int output_angle = position_deg_ + trim_;
    output_angle = std::min(std::max(output_angle, kServoMinDeg), kServoMaxDeg);

    ESP_ERROR_CHECK(ledc_set_duty(speed_mode_, channel_, AngleToDuty(output_angle)));
    ESP_ERROR_CHECK(ledc_update_duty(speed_mode_, channel_));
}
