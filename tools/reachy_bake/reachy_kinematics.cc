// SPDX-License-Identifier: Apache-2.0
// C++ port of pollen-robotics/reachy_mini_rust_kinematics (Apache-2.0).
#include "reachy_kinematics.h"
#include <cmath>

namespace reachy {

static inline Mat4 Multiply(const Mat4& A, const Mat4& B) {
    Mat4 C{};
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += A.m[i][k] * B.m[k][j];
            C.m[i][j] = s;
        }
    return C;
}

static inline Mat4 Translate(float x, float y, float z) {
    Mat4 r{};
    r.m[0][0] = 1; r.m[1][1] = 1; r.m[2][2] = 1; r.m[3][3] = 1;
    r.m[0][3] = x; r.m[1][3] = y; r.m[2][3] = z;
    return r;
}

Mat4 MakePose(float x, float y, float z, float roll, float pitch, float yaw) {
    const float ca = std::cos(roll), sa = std::sin(roll);
    const float cb = std::cos(pitch), sb = std::sin(pitch);
    const float cc = std::cos(yaw), sc = std::sin(yaw);
    // R = Rz(yaw)·Ry(pitch)·Rx(roll)
    Mat4 r{};
    r.m[0][0] = cc * cb;
    r.m[0][1] = cc * sb * sa - sc * ca;
    r.m[0][2] = cc * sb * ca + sc * sa;
    r.m[1][0] = sc * cb;
    r.m[1][1] = sc * sb * sa + cc * ca;
    r.m[1][2] = sc * sb * ca - cc * sa;
    r.m[2][0] = -sb;
    r.m[2][1] = cb * sa;
    r.m[2][2] = cb * ca;
    r.m[0][3] = x; r.m[1][3] = y; r.m[2][3] = z;
    r.m[3][3] = 1;
    return r;
}

static inline float WrapAngle(float a) {
    constexpr float k2Pi = 2.0f * 3.14159265358979323846f;
    return a - k2Pi * std::floor((a + 3.14159265358979323846f) / k2Pi);
}

// 6 个分支几何（来自 kinematics_data.json）。solution：0→-1，1→+1。
static const Branch kBranches[6] = {
    { {0.020648178337122566f, 0.021763723638894568f, 1.0345743467476964e-07f},
      {{{ 0.8660247915798898f, -0.5000010603626028f, -2.298079077119539e-06f, -0.009999848080267933f},
        { 4.490195936008854e-06f, 3.1810770986818273e-06f, 0.999999999984859f, -0.07663346037245178f},
        {-0.500001060347722f, -0.8660247915770963f, 4.999994360718464e-06f, 0.03666015757925319f},
        { 0,0,0,1}}}, -1.0f },
    { {0.00852381571767217f, 0.028763668526131346f, 1.183437210727778e-07f},
      {{{-0.8660211183436269f, 0.5000074225224785f, 2.298069723064582e-06f, -0.01000055227585102f},
        {-4.490219645842903e-06f, -3.181063409649239e-06f, -0.999999999984859f, 0.07663346037219607f},
        {-0.5000074225075973f, -0.8660211183408337f, 5.00001124330122e-06f, 0.03666008712637943f},
        { 0,0,0,1}}}, 1.0f },
    { {-0.029172011376922807f, 0.0069999429399361995f, 4.0290270064691214e-08f},
      {{{ 6.326794896519466e-06f, 0.9999999999799852f, -7.0550646912150425e-12f, -0.009999884140839245f},
        {-1.0196153102346142e-06f, 1.3505961633338446e-11f, 0.9999999999994795f, -0.07663346037438698f},
        { 0.9999999999794655f, -6.326794896940104e-06f, 1.0196153098685706e-06f, 0.036660683387545835f},
        { 0,0,0,1}}}, -1.0f },
    { {-0.029172040355214434f, -0.0069999960097160766f, -3.1608172912367394e-08f},
      {{{-3.673205069955933e-06f, -0.9999999999932537f, -6.767968877969483e-14f, -0.010000000000897517f},
        { 1.0196153102837198e-06f, -3.6775764393585005e-12f, -0.9999999999994795f, 0.0766334603742898f},
        { 0.9999999999927336f, -3.673205070385213e-06f, 1.0196153102903487e-06f, 0.03666065685180194f},
        { 0,0,0,1}}}, 1.0f },
    { {0.008523809101930114f, -0.028763713010385224f, -1.4344916837716326e-07f},
      {{{-0.8660284647694133f, -0.4999946981757419f, 2.298079429767357e-06f, -0.010000231529504576f},
        { 4.490172883391843e-06f, -3.1811099293773187e-06f, 0.9999999999848591f, -0.07663346037246624f},
        {-0.4999946981608617f, 0.8660284647666201f, 4.999994384073154e-06f, 0.03666016059492482f},
        { 0,0,0,1}}}, -1.0f },
    { {0.020648186722822436f, -0.02176369606185343f, -8.957920105689965e-08f},
      {{{ 0.8660247915798897f, 0.5000010603626025f, -2.298069644866714e-06f, -0.009999527331574583f},
        {-4.490196220318687e-06f, 3.1810964558725514e-06f, -0.9999999999848591f, 0.07663346037272492f},
        {-0.500001060347722f, 0.8660247915770967f, 5.000011266610794e-06f, 0.036660231042625266f},
        { 0,0,0,1}}}, 1.0f },
};

bool InverseKinematics(const Mat4& pose_in, float joint_rad[6], float body_yaw) {
    Mat4 pose = pose_in;
    if (body_yaw != 0.0f) {
        // 机构学上对平台绕 Z 旋转 -yaw（本机 body_yaw 恒 0，保留以保持与原版一致）
        const float c = std::cos(-body_yaw), s = std::sin(-body_yaw);
        Mat4 R{};
        R.m[0][0] = c; R.m[0][1] = -s; R.m[1][0] = s; R.m[1][1] = c; R.m[2][2] = 1; R.m[3][3] = 1;
        pose = Multiply(R, pose);
    }

    const float rs = kMotorArmLength;
    const float rp = kRodLength;
    bool ok = true;
    for (int k = 0; k < 6; k++) {
        const Branch& b = kBranches[k];
        Mat4 bp = Translate(b.branch_platform[0], b.branch_platform[1], b.branch_platform[2]);
        // branch_motor = T_motor_world * pose * translate(bp)
        // （Rust: t_world_motor = inv(T_motor_world) 存入; IK 里再 inv 一次 = T_motor_world）
        Mat4 bm = Multiply(Multiply(b.T_motor_world, pose), bp);
        const float px = bm.m[0][3];
        const float py = bm.m[1][3];
        const float pz = bm.m[2][3];

        const float px2 = px * px, py2 = py * py, pz2 = pz * pz;
        const float rp2 = rp * rp, rs2 = rs * rs;

        const float x = px2 + 2.0f * px * rs + py2 + pz2 - rp2 + rs2;

        const float disc =
            -px2 * px2
            - 2.0f * px2 * py2
            - 2.0f * px2 * pz2
            + 2.0f * px2 * rp2
            + 2.0f * px2 * rs2
            - py2 * py2
            - 2.0f * py2 * pz2
            + 2.0f * py2 * rp2
            + 2.0f * py2 * rs2
            - pz2 * pz2
            + 2.0f * pz2 * rp2
            - 2.0f * pz2 * rs2
            - rp2 * rp2
            + 2.0f * rp2 * rs2
            - rs2 * rs2;

        // 工作空间边界: disc 微负(杆完全伸直)时夹到 0 给出边界解，避免 NaN/跳变。
        // 仅当严重为负(>1e-3)才视作真正不可达。
        if (disc < -1e-3f) { ok = false; joint_rad[k] = 0.0f; continue; }
        float d = disc < 0.0f ? 0.0f : disc;
        const float y = 2.0f * py * rs + b.solution * std::sqrt(d);
        joint_rad[k] = WrapAngle(2.0f * std::atan2(y, x));
    }
    return ok;
}

}  // namespace reachy
