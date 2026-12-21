// SPDX-License-Identifier: CC-BY-NC-SA-4.0
#pragma once

// 单路 9g 舵机 PWM 输出（50 Hz，13-bit LEDC）。
// 负责引脚绑定、trim、位置限幅与速率限制。FlashReachMini 原创实现。

#include "driver/ledc.h"

class ServoChannel {
public:
    ServoChannel() = default;
    ~ServoChannel();

    void Attach(int pin);
    void Detach();
    bool IsAttached() const { return attached_; }

    void SetTrim(int trim) { trim_ = trim; }
    int GetTrim() const { return trim_; }

    // 0 表示关闭限速；单位：度/秒。
    void SetRateLimit(int degrees_per_second) { rate_limit_dps_ = degrees_per_second; }
    void DisableRateLimit() { rate_limit_dps_ = 0; }

    // 目标角度为 0–180°（不含 trim；输出时叠加 trim 再限幅）。
    void SetPosition(int degrees);
    int GetPosition() const { return position_deg_; }

private:
    void Write(int degrees);
    uint32_t AngleToDuty(int angle) const;

    bool attached_ = false;
    int pin_ = -1;
    int trim_ = 0;
    int position_deg_ = 90;
    int rate_limit_dps_ = 0;
    uint32_t last_write_ms_ = 0;
    ledc_mode_t speed_mode_ = LEDC_LOW_SPEED_MODE;
    ledc_channel_t channel_ = LEDC_CHANNEL_0;
};
