// SPDX-License-Identifier: Apache-2.0
// C++ port of pollen-robotics/reachy_mini_rust_kinematics (Apache-2.0);
// kinematics data from reachy_mini/assets/kinematics_data.json.
#ifndef REACHY_KINEMATICS_H
#define REACHY_KINEMATICS_H

// Reachy Mini Stewart 平台闭式逆运动学（C++ 移植，电脑端烘焙工具用）
// 1:1 移植自 pollen-robotics/reachy_mini_rust_kinematics/src/lib.rs 的
// Kinematics::inverse_kinematics。数据来自 reachy_mini/assets/kinematics_data.json。
// 仅用于离线烘焙，不进 ESP32 固件。

#include <cmath>

namespace reachy {

struct Mat4 {
    float m[4][4];
};

constexpr float kMotorArmLength = 0.04f;   // rs
constexpr float kRodLength     = 0.085f;  // rp
constexpr float kHeadZOffset   = 0.177f;

struct Branch {
    float branch_platform[3];
    Mat4  T_motor_world;
    float solution;  // ±1
};

// 外旋 xyz（roll,pitch,yaw 弧度）+ 平移 → 4x4。对应 scipy from_euler("xyz") = Rz·Ry·Rx
Mat4 MakePose(float x, float y, float z, float roll, float pitch, float yaw);

// 闭式 IK：位姿 → 6 关节角(弧度)。body_yaw 固定 0（无底座自转电机）。
bool InverseKinematics(const Mat4& pose, float joint_rad[6], float body_yaw = 0.0f);

inline Mat4 NeutralPose() { return MakePose(0, 0, kHeadZOffset, 0, 0, 0); }

}  // namespace reachy

#endif
