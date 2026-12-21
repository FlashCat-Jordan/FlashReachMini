/*
    Reachy Mini 风格的控制器（MCP 协议）
    6 个舵机当作 stewart_1..6 并联平台电机；
    舞蹈动作由 ReachyPlayer 播放离线烘焙表。
*/

#include <cJSON.h>
#include <esp_log.h>

#include <cstdlib>
#include <cstring>

#include "application.h"
#include "board.h"
#include "config.h"
#include "device_state.h"
#include "mcp_server.h"
#include "otto_emoji_display.h"
#include "servo_platform.h"
#include "power_manager.h"
#include "reachy_player.h"
#include "sdkconfig.h"
#include "settings.h"
#include <wifi_manager.h>

#include <esp_timer.h>
#include <esp_system.h>  // esp_random()
#include <atomic>

#define TAG "OttoController"

// ---- 自主手势引擎动作表（须在类前定义，供 PickMoveList 的 sizeof/count 使用）----
// 名字须与 reachy_dances_data.h 的 kBakedMoves 一致。
namespace {
const char* const kG_SpeakHappy[] = {    // 说话+开心/积极
    "happy_dance", "laughing", "excited_wiggle", "wave_hello", "happy_bounce",
    "boogie", "salsa", "mamba", "twirl", "disco_point"};
const int kG_SpeakHappyN = (int)(sizeof(kG_SpeakHappy)/sizeof(kG_SpeakHappy[0]));
const char* const kG_SpeakSad[] = {      // 说话+难过/低落
    "sad_droop", "bored_sag", "drowsy", "slow_lower_head", "float_bob"};
const int kG_SpeakSadN = (int)(sizeof(kG_SpeakSad)/sizeof(kG_SpeakSad[0]));
const char* const kG_SpeakAngry[] = {     // 说话+生气
    "angry_shake", "off_balance", "zigzag", "headbang_fast"};
const int kG_SpeakAngryN = (int)(sizeof(kG_SpeakAngry)/sizeof(kG_SpeakAngry[0]));
const char* const kG_SpeakSurprise[] = { // 说话+惊讶/害怕
    "surprised", "alert_gaze", "flinch", "spring_up", "pogo"};
const int kG_SpeakSurpriseN = (int)(sizeof(kG_SpeakSurprise)/sizeof(kG_SpeakSurprise[0]));
const char* const kG_SpeakShy[] = {      // 说话+害羞
    "shy_hide", "coy_tuck", "bashful", "shy_peek_back", "timid_nod", "shy_blush"};
const int kG_SpeakShyN = (int)(sizeof(kG_SpeakShy)/sizeof(kG_SpeakShy[0]));
const char* const kG_SpeakThink[] = {    // 说话+思考/好奇
    "thinking", "curious_scan", "ponder_nod", "watchful", "head_tilt_slow", "curious_lean"};
const int kG_SpeakThinkN = (int)(sizeof(kG_SpeakThink)/sizeof(kG_SpeakThink[0]));
const char* const kG_SpeakNeutral[] = {  // 说话+中性：万能舒缓、不夸张
    "gentle_nod", "look_left_right", "head_tilt_slow", "ponder_nod", "breathe",
    "shy_glance", "float_bob", "wave_dance", "mamba"};
const int kG_SpeakNeutralN = (int)(sizeof(kG_SpeakNeutral)/sizeof(kG_SpeakNeutral[0]));
const char* const kG_Listen[] = {        // 聆听中：专注、留意用户、不夸张
    "look_left_right", "curious_scan", "watchful", "gentle_nod", "alert_gaze",
    "peek_left", "peek_right", "shy_glance", "scanning_horizon", "gentle_bounce"};
const int kG_ListenN = (int)(sizeof(kG_Listen)/sizeof(kG_Listen[0]));
const char* const kG_Idle[] = {          // 待机：闲适、稀疏
    "breathe", "float_bob", "drowsy", "slow_lower_head", "head_tilt_slow",
    "gentle_bounce", "ponder_nod"};
const int kG_IdleN = (int)(sizeof(kG_Idle)/sizeof(kG_Idle[0]));
}  // namespace

class OttoController {
private:
    ServoPlatform servos_;
    ReachyPlayer* reachy_player_ = nullptr;
    TaskHandle_t action_task_handle_ = nullptr;
    QueueHandle_t action_queue_;
    volatile bool stop_flag_ = false;
    bool is_action_in_progress_ = false;

    // ---- 自主手势引擎 ----
    // 1Hz esp_timer 轮询对话状态(说话/聆听/待机)+ 情绪码，按需入队一个短动作。
    // 只判断+入队，真正舵机运动仍在 otto_action 任务跑（最高优先级但每步 vTaskDelay 让出 CPU）。
    // 性能：tick 极轻；只在"非忙"时入队，不堆积；冷却避免动作太密。
    esp_timer_handle_t gesture_timer_ = nullptr;
    std::atomic<bool> gesture_enabled_{true};  // 可被 MCP 工具 self.otto.set_auto_gesture 开关
    uint32_t last_gesture_ms_ = 0;              // 上次入队手势的时刻（esp_timer_get_time/1000）

    // 选动作表（按状态×情绪）。定义在类之前的文件作用域（kG_*）。
    struct MoveList { const char* const* moves; int n; int cooldown_ms; int jitter_ms; int bpm; };

    static void GestureTick(void* arg) {
        OttoController* c = static_cast<OttoController*>(arg);
        c->MaybeGesture();
    }

    // 根据状态+情绪挑一个动作列表。返回 nullptr=该状态不做手势。
    const MoveList* PickMoveList(DeviceState state, int emo) {
        // 待机：闲适、稀疏
        if (state == kDeviceStateIdle || state == kDeviceStateAmbientListening) {
            static const MoveList idle{kG_Idle, kG_IdleN, 9000, 6000, 114};
            return &idle;
        }
        // 聆听中：专注、不夸张、中等频率
        if (state == kDeviceStateListening) {
            static const MoveList listen{kG_Listen, kG_ListenN, 4000, 3000, 114};
            return &listen;
        }
        // 说话中：按情绪分桶，短动作(4拍≈2s)不盖过语音
        if (state == kDeviceStateSpeaking) {
            switch (emo) {
                case 1: { static const MoveList m{kG_SpeakHappy,    kG_SpeakHappyN,    2200, 1500, 128}; return &m; }
                case 2: { static const MoveList m{kG_SpeakSad,     kG_SpeakSadN,      3000, 1500, 100}; return &m; }
                case 3: { static const MoveList m{kG_SpeakAngry,   kG_SpeakAngryN,    2500, 1200, 130}; return &m; }
                case 4: { static const MoveList m{kG_SpeakSurprise,kG_SpeakSurpriseN, 2200, 1200, 130}; return &m; }
                case 5: { static const MoveList m{kG_SpeakThink,   kG_SpeakThinkN,    3000, 1500, 108}; return &m; }
                case 6: { static const MoveList m{kG_SpeakShy,     kG_SpeakShyN,      2800, 1500, 112}; return &m; }
                default:{ static const MoveList m{kG_SpeakNeutral, kG_SpeakNeutralN,  2600, 1500, 114}; return &m; }
            }
        }
        return nullptr;  // connecting/starting/upgrading/... 不做手势
    }

    void MaybeGesture() {
        if (!gesture_enabled_.load(std::memory_order_relaxed)) return;
        // 正在播动作（含用户/AI 主动点的）就不插队，避免堆叠
        if (is_action_in_progress_) return;
        // 队列里已有待执行项也不插（避免连发）
        if (uxQueueMessagesWaiting(action_queue_) > 0) return;

        DeviceState state = Application::GetInstance().GetDeviceState();
        int emo = OttoGetEmotionCode();
        const MoveList* ml = PickMoveList(state, emo);
        if (!ml || ml->n <= 0) return;

        uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);
        uint32_t cooldown = ml->cooldown_ms + (esp_random() % (ml->jitter_ms + 1));
        if (now - last_gesture_ms_ < cooldown) return;  // 冷却未到

        // 随机挑一个动作，入队（1 cycle，短动作）
        int idx = (int)(esp_random() % ml->n);
        QueueAction(ACTION_REACHY_DANCE, 1, ml->bpm, ml->moves[idx]);
        last_gesture_ms_ = now;
        ESP_LOGI(TAG, "手势引擎: state=%d emo=%d → %s (bpm %d)", (int)state, emo, ml->moves[idx], ml->bpm);
    }

    struct OttoActionParams {
        int action_type;
        int cycles;
        int bpm;
        char move_name[32];
        // 堆上 strdup 的 JSON，由 ActionTask 消费后 free。不内联进结构体——
        // 内联 4K × 队列深度 10 = 41KB 常驻堆，会挤崩 mbedTLS 的 esp-aes 大块分配，
        // 导致 MQTT publish tools/list 时 "Failed to allocate memory" → 云端断连。
        char* servo_sequence_json;
    };

    enum ActionType {
        ACTION_HOME = 1,
        ACTION_SERVO_SEQUENCE = 2,
        ACTION_REACHY_DANCE = 3,
        ACTION_SET_REACHY_ZERO = 4,
        ACTION_PLAY_USER_MOVE = 5,
    };

    static void ActionTask(void* arg) {
        OttoController* c = static_cast<OttoController*>(arg);
        OttoActionParams params;
        c->servos_.AttachAll();

        while (true) {
            if (xQueueReceive(c->action_queue_, &params, pdMS_TO_TICKS(1000)) == pdTRUE) {
                c->stop_flag_ = false;
                ESP_LOGI(TAG, "执行动作: %d", params.action_type);
                PowerManager::PauseBatteryUpdate();
                c->is_action_in_progress_ = true;

                if (params.action_type == ACTION_REACHY_DANCE) {
                    c->reachy_player_->Play(params.move_name, params.cycles, params.bpm, &c->stop_flag_);
                } else if (params.action_type == ACTION_PLAY_USER_MOVE) {
                    c->reachy_player_->PlayUserMove(params.move_name, params.cycles, &c->stop_flag_);
                } else if (params.action_type == ACTION_SET_REACHY_ZERO) {
                    c->reachy_player_->SaveCurrentAsZero();
                } else if (params.action_type == ACTION_HOME) {
                    c->reachy_player_->Home();
                } else if (params.action_type == ACTION_SERVO_SEQUENCE) {
                    ExecuteServoSequence(c, params.servo_sequence_json);
                }

                // servo_sequence_json 是堆上 strdup 的，消费完即释放，避免泄漏
                if (params.servo_sequence_json) {
                    free(params.servo_sequence_json);
                    params.servo_sequence_json = nullptr;
                }

                c->is_action_in_progress_ = false;
                PowerManager::ResumeBatteryUpdate();
                vTaskDelay(pdMS_TO_TICKS(20));
            }
        }
    }

    static void ExecuteServoSequence(OttoController* c, const char* json_str) {
        cJSON* json = cJSON_Parse(json_str);
        if (!json) {
            ESP_LOGE(TAG, "舵机序列JSON解析失败: %s", json_str);
            return;
        }
        cJSON* actions = cJSON_GetObjectItem(json, "a");
        if (!cJSON_IsArray(actions)) {
            ESP_LOGE(TAG, "舵机序列格式错误: 'a'不是数组");
            cJSON_Delete(json);
            return;
        }
        int n = cJSON_GetArraySize(actions);

        int seq_delay = 0;
        cJSON* d_item = cJSON_GetObjectItem(json, "d");
        if (cJSON_IsNumber(d_item)) {
            seq_delay = d_item->valueint;
            if (seq_delay < 0) seq_delay = 0;
        }

        const char* names[SERVO_COUNT] = {"s1", "s2", "s3", "s4", "s5", "s6"};
        int cur[SERVO_COUNT] = {90, 90, 90, 90, 90, 90};

        for (int i = 0; i < n; i++) {
            if (c->stop_flag_) break;
            cJSON* item = cJSON_GetArrayItem(actions, i);
            if (!cJSON_IsObject(item)) continue;

            cJSON* osc = cJSON_GetObjectItem(item, "osc");
            if (cJSON_IsObject(osc)) {
                int amp[SERVO_COUNT] = {0};
                int cen[SERVO_COUNT] = {0};
                float ph[SERVO_COUNT] = {0};
                int period = 300;
                float steps = 8.0f;

                cJSON* a_item = cJSON_GetObjectItem(osc, "a");
                if (cJSON_IsObject(a_item)) {
                    for (int j = 0; j < SERVO_COUNT; j++) {
                        cJSON* v = cJSON_GetObjectItem(a_item, names[j]);
                        if (cJSON_IsNumber(v)) {
                            int a = v->valueint;
                            if (a >= 10 && a <= 90) amp[j] = a;
                        }
                    }
                }
                for (int j = 0; j < SERVO_COUNT; j++) cen[j] = 90;
                cJSON* o_item = cJSON_GetObjectItem(osc, "o");
                if (cJSON_IsObject(o_item)) {
                    for (int j = 0; j < SERVO_COUNT; j++) {
                        cJSON* v = cJSON_GetObjectItem(o_item, names[j]);
                        if (cJSON_IsNumber(v)) {
                            int cv = v->valueint;
                            if (cv >= 0 && cv <= 180) cen[j] = cv;
                        }
                    }
                }
                cJSON* ph_item = cJSON_GetObjectItem(osc, "ph");
                if (cJSON_IsObject(ph_item)) {
                    for (int j = 0; j < SERVO_COUNT; j++) {
                        cJSON* v = cJSON_GetObjectItem(ph_item, names[j]);
                        if (cJSON_IsNumber(v)) ph[j] = (float)(v->valuedouble * 3.141592653589793 / 180.0);
                    }
                }
                cJSON* p_item = cJSON_GetObjectItem(osc, "p");
                if (cJSON_IsNumber(p_item)) {
                    period = p_item->valueint;
                    if (period < 100) period = 100;
                    if (period > 3000) period = 3000;
                }
                cJSON* c_item = cJSON_GetObjectItem(osc, "c");
                if (cJSON_IsNumber(c_item)) {
                    steps = (float)c_item->valuedouble;
                    if (steps < 0.1f) steps = 0.1f;
                    if (steps > 20.0f) steps = 20.0f;
                }
                c->servos_.Oscillate(amp, cen, period, ph, steps);
                for (int j = 0; j < SERVO_COUNT; j++) cur[j] = cen[j];
            } else {
                int target[SERVO_COUNT];
                for (int j = 0; j < SERVO_COUNT; j++) target[j] = cur[j];
                cJSON* s_item = cJSON_GetObjectItem(item, "s");
                if (cJSON_IsObject(s_item)) {
                    for (int j = 0; j < SERVO_COUNT; j++) {
                        cJSON* v = cJSON_GetObjectItem(s_item, names[j]);
                        if (cJSON_IsNumber(v)) {
                            int p = v->valueint;
                            if (p >= 0 && p <= 180) target[j] = p;
                        }
                    }
                }
                int speed = 1000;
                cJSON* v_item = cJSON_GetObjectItem(item, "v");
                if (cJSON_IsNumber(v_item)) {
                    speed = v_item->valueint;
                    if (speed < 100) speed = 100;
                    if (speed > 3000) speed = 3000;
                }
                c->servos_.MoveTo(speed, target);
                for (int j = 0; j < SERVO_COUNT; j++) cur[j] = target[j];
            }

            int delay_after = 0;
            cJSON* d2 = cJSON_GetObjectItem(item, "d");
            if (cJSON_IsNumber(d2)) {
                delay_after = d2->valueint;
                if (delay_after < 0) delay_after = 0;
            }
            if (delay_after > 0 && i < n - 1) vTaskDelay(pdMS_TO_TICKS(delay_after));
        }

        if (seq_delay > 0 && uxQueueMessagesWaiting(c->action_queue_) > 0) {
            vTaskDelay(pdMS_TO_TICKS(seq_delay));
        }
        cJSON_Delete(json);
    }

    void StartActionTaskIfNeeded() {
        if (action_task_handle_ == nullptr) {
            xTaskCreate(ActionTask, "otto_action", 1024 * 8, this, configMAX_PRIORITIES - 1,
                        &action_task_handle_);  // 8K：OttoActionParams(4K servo_sequence_json)+ cJSON/MoveServos 用栈余量
        }
    }

    void QueueAction(int action_type, int cycles = 0, int bpm = 0, const char* move_name = nullptr) {
        OttoActionParams params = {action_type, cycles, bpm, "", nullptr};
        if (move_name) strncpy(params.move_name, move_name, sizeof(params.move_name) - 1);
        xQueueSend(action_queue_, &params, portMAX_DELAY);
        StartActionTaskIfNeeded();
    }

    // 录制器预览可能含较多关键帧，上限 8KB（约 110 帧）足够；超出拒绝，避免单次堆占过大。
    static constexpr size_t kMaxServoSequenceJson = 8192;

    void QueueServoSequence(const char* json) {
        if (!json || !json[0]) return;
        size_t len = strlen(json);
        if (len >= kMaxServoSequenceJson) {
            ESP_LOGE(TAG, "序列JSON过长(%zu字节, 上限%zu)，请分段发送", len, kMaxServoSequenceJson);
            return;
        }
        OttoActionParams params = {ACTION_SERVO_SEQUENCE, 0, 0, "", nullptr};
        params.servo_sequence_json = strdup(json);  // 堆上拷贝；ActionTask 消费后 free
        if (!params.servo_sequence_json) {
            ESP_LOGE(TAG, "strdup 失败(内存不足)");
            return;
        }
        xQueueSend(action_queue_, &params, portMAX_DELAY);
        StartActionTaskIfNeeded();
    }

    // 入队用户录制动作（name 复用 move_name[32]，cycles 复用 OttoActionParams.cycles）。
    void QueueUserMove(const char* name, int cycles) {
        QueueAction(ACTION_PLAY_USER_MOVE, cycles, 0, name);
    }

    void LoadTrimsFromNVS() {
        Settings settings("otto_trims", false);
        int t[6];
        t[0] = settings.GetInt("s1", 0);
        t[1] = settings.GetInt("s2", 0);
        t[2] = settings.GetInt("s3", 0);
        t[3] = settings.GetInt("s4", 0);
        t[4] = settings.GetInt("s5", 0);
        t[5] = settings.GetInt("s6", 0);
        ESP_LOGI(TAG, "从NVS加载trim: %d %d %d %d %d %d", t[0], t[1], t[2], t[3], t[4], t[5]);
        servos_.SetTrims(t[0], t[1], t[2], t[3], t[4], t[5]);
        if (reachy_player_) reachy_player_->SetTrims(t);
    }

public:
    OttoController(const HardwareConfig& hw) {
        // 6 个 stewart 舵机引脚（顺序 = stewart_1..6；装配不同请改 config.h 的 servo_index）
        servos_.Init(hw.left_leg_pin, hw.right_leg_pin, hw.left_foot_pin, hw.right_foot_pin,
                   hw.left_hand_pin, hw.right_hand_pin);
        ESP_LOGI(TAG, "stewart 引脚: %d %d %d %d %d %d",
                 hw.left_leg_pin, hw.right_leg_pin, hw.left_foot_pin, hw.right_foot_pin,
                 hw.left_hand_pin, hw.right_hand_pin);

        reachy_player_ = new ReachyPlayer(servos_.GetChannels(), REACHY_STEWART_CONFIG);
        reachy_player_->LoadZeroFromNvs();

        LoadTrimsFromNVS();

        action_queue_ = xQueueCreate(10, sizeof(OttoActionParams));
        QueueAction(ACTION_HOME);
        RegisterMcpTools();

        // 自主手势引擎：1Hz esp_timer，在说话/聆听/待机时按情绪随机做短动作。
        // esp_timer 任务优先级低，只判断+入队；舵机运动仍在 otto_action 任务。
        const esp_timer_create_args_t tcfg = {
            .callback = GestureTick,
            .arg = this,
            .dispatch_method = ESP_TIMER_TASK,
            .name = "otto_gesture",
        };
        if (esp_timer_create(&tcfg, &gesture_timer_) == ESP_OK) {
            esp_timer_start_periodic(gesture_timer_, 1000 * 1000);  // 1s
            ESP_LOGI(TAG, "自主手势引擎已启动(1Hz)");
        } else {
            ESP_LOGE(TAG, "手势 esp_timer 创建失败");
        }
    }

    // 手势引擎是否在播动作（供网页/调试）。不暴露 is_action_in_progress_ 内部细节。
    bool IsBusy() const { return is_action_in_progress_; }
    void SetAutoGesture(bool en) { gesture_enabled_.store(en, std::memory_order_relaxed); }
    bool IsAutoGestureEnabled() const { return gesture_enabled_.load(std::memory_order_relaxed); }

    void RegisterMcpTools() {
        auto& mcp = McpServer::GetInstance();
        ESP_LOGI(TAG, "开始注册MCP工具...");

        // ---- self.otto.dance ----
        // 描述故意不内联 120 个动作名（会撑爆 tools/list 8000 字节分页，复现 emotion bug），
        // 动作清单改用 self.otto.list_dances 在线查询。
        mcp.AddTool(
            "self.otto.dance",
            "让机器人跳预设舞蹈/表情动作。move: 动作名(用 self.otto.list_dances 查询全部120个动作)；"
            "cycles: 重复1-10；bpm: 节拍60-180(默认114)。",
            PropertyList({Property("move", kPropertyTypeString, "simple_nod"),
                           Property("cycles", kPropertyTypeInteger, 1, 1, 10),
                           Property("bpm", kPropertyTypeInteger, 114, 60, 180)}),
            [this](const PropertyList& properties) -> ReturnValue {
                std::string move = properties["move"].value<std::string>();
                int cycles = properties["cycles"].value<int>();
                int bpm = properties["bpm"].value<int>();
                QueueAction(ACTION_REACHY_DANCE, cycles, bpm, move.c_str());
                return true;
            });

        // ---- self.otto.set_reachy_zero ----
        mcp.AddTool(
            "self.otto.set_reachy_zero",
            "标定头部水平零位：先把6个舵机手动调到头部水平的姿态，再调用本工具，"
            "系统会把当前舵机读数固化为stewart零位并永久保存。之后跳舞的偏移量都以此为基准。",
            PropertyList(),
            [this](const PropertyList& properties) -> ReturnValue {
                QueueAction(ACTION_SET_REACHY_ZERO);
                return "已校准头部零位并保存";
            });

        // ---- self.otto.play_user_move ----
        // 播放用户用网页控制台录制并烘焙进固件的动作。描述故意保持简短、不内联动作名，
        // 避免重蹈 self.otto.emotion 撑爆 8000 字节 tools/list 分页的覆辙（动作名改用
        // self.otto.list_user_moves 在调用时返回）。
        mcp.AddTool(
            "self.otto.play_user_move",
            "播放用户自定义录制动作。name: 动作名(用 self.otto.list_user_moves 查询可用列表)；"
            "cycles: 重复次数1-10(默认1)。",
            PropertyList({Property("name", kPropertyTypeString, ""),
                           Property("cycles", kPropertyTypeInteger, 1, 1, 10)}),
            [this](const PropertyList& properties) -> ReturnValue {
                std::string name = properties["name"].value<std::string>();
                if (name.empty()) return "错误：name 不能为空，用 self.otto.list_user_moves 查询可用动作";
                int cycles = properties["cycles"].value<int>();
                QueueUserMove(name.c_str(), cycles);
                return "已入队用户动作: " + name;
            });

        // ---- self.otto.list_user_moves ----
        mcp.AddTool(
            "self.otto.list_user_moves",
            "列出所有已烘焙进固件的用户录制动作名（逗号分隔）。",
            PropertyList(),
            [](const PropertyList& properties) -> ReturnValue {
                std::string names;
                // 直接读静态烘焙表（reachy_user_moves_data.h，经 reachy_player.h include），
                // 不依赖实例状态。
                for (int i = 0; i < reachy::kBakedUserMoveCount; i++) {
                    if (i) names += ",";
                    names += reachy::kBakedUserMoves[i].name;
                }
                if (names.empty()) return "（暂无用户录制动作；用网页控制台『动作录制』面板录制并烘焙后即出现）";
                return names;
            });

        // ---- self.otto.list_dances ----
        // 返回全部预设舞蹈/动作名（逗号分隔），供 AI 选 self.otto.dance 的 move 参数。
        // 不内联进 dance 描述以避免 tools/list 8000 字节分页。
        mcp.AddTool(
            "self.otto.list_dances",
            "列出全部预设舞蹈/动作名（逗号分隔），用于 self.otto.dance 的 move 参数。",
            PropertyList(),
            [](const PropertyList& properties) -> ReturnValue {
                std::string names;
                for (int i = 0; i < reachy::kBakedMoveCount; i++) {
                    if (i) names += ",";
                    names += reachy::kBakedMoves[i].name;
                }
                return names;
            });

        // ---- self.otto.action (home) ----
        mcp.AddTool(
            "self.otto.action",
            "执行机器人基础动作。action: home(回到水平零位)。",
            PropertyList({Property("action", kPropertyTypeString, "home")}),
            [this](const PropertyList& properties) -> ReturnValue {
                std::string action = properties["action"].value<std::string>();
                if (action == "home") { QueueAction(ACTION_HOME); return true; }
                return "错误：可用动作: home。跳舞请用 self.otto.dance。";
            });

        // ---- self.otto.servo_sequences ----
        mcp.AddTool(
            "self.otto.servo_sequences",
            "AI自定义舵机动作（即兴动作）。支持分段发送：超过5个序列建议连续多次调用，系统自动排队顺序执行。"
            "舵机为 stewart_1..6，键名 s1..s6，值0-180度，90=水平零位（实际零位以标定为准）。"
            "sequence: 序列对象，含'a'动作数组，顶层可选'd'(序列间延迟毫秒)。"
            "普通模式：'s'舵机位置对象(s1..s6:0-180)，'v'移动速度100-3000ms(默认1000)，'d'动作后延迟ms；"
            "振荡模式：'osc'对象含'a'振幅(10-90度),'o'中心角度(0-180),'ph'相位差(度),'p'周期100-3000ms,'c'周期数0.1-20.0。"
            "示例: {\"sequence\":\"{\\\"a\\\":[{\\\"s\\\":{\\\"s1\\\":100,\\\"s2\\\":80},\\\"v\\\":1000}],\\\"d\\\":500}\"}",
            PropertyList({Property("sequence", kPropertyTypeString,
                                   "{\"a\":[{\"s\":{\"s1\":90,\"s2\":90},\"v\":1000}]}")}),
            [this](const PropertyList& properties) -> ReturnValue {
                std::string seq = properties["sequence"].value<std::string>();
                QueueServoSequence(seq.c_str());
                return true;
            });

        // ---- self.otto.stop ----
        mcp.AddTool("self.otto.stop", "立即停止所有动作并复位", PropertyList(),
                           [this](const PropertyList& properties) -> ReturnValue {
                               stop_flag_ = true;
                               xQueueReset(action_queue_);
                               is_action_in_progress_ = false;
                               PowerManager::ResumeBatteryUpdate();
                               QueueAction(ACTION_HOME);
                               return true;
                           });

        // ---- self.otto.set_trim ----
        mcp.AddTool(
            "self.otto.set_trim",
            "校准单个stewart舵机微调并永久保存。servo: s1..s6；trim_value: -50到50度。",
            PropertyList({Property("servo", kPropertyTypeString, "s1"),
                          Property("trim_value", kPropertyTypeInteger, 0, -50, 50)}),
            [this](const PropertyList& properties) -> ReturnValue {
                std::string servo = properties["servo"].value<std::string>();
                int trim_value = properties["trim_value"].value<int>();
                Settings settings("otto_trims", true);
                int t[6];
                Settings rd("otto_trims", false);
                for (int k = 0; k < 6; k++) {
                    char key[8]; snprintf(key, sizeof(key), "s%d", k + 1);
                    t[k] = rd.GetInt(key, 0);
                }
                bool ok = false;
                for (int k = 0; k < 6; k++) {
                    char key[8]; snprintf(key, sizeof(key), "s%d", k + 1);
                    if (servo == std::string(key)) { t[k] = trim_value; settings.SetInt(key, trim_value); ok = true; break; }
                }
                if (!ok) return "错误：servo 必须是 s1..s6";
                servos_.SetTrims(t[0], t[1], t[2], t[3], t[4], t[5]);
                if (reachy_player_) reachy_player_->SetTrims(t);
                return "舵机 " + servo + " 微调设为 " + std::to_string(trim_value) + " 度，已保存";
            });

        // ---- self.otto.get_trims ----
        mcp.AddTool("self.otto.get_trims", "获取6个stewart舵机微调", PropertyList(),
                           [this](const PropertyList& properties) -> ReturnValue {
                               Settings rd("otto_trims", false);
                               int t[6];
                               for (int k = 0; k < 6; k++) {
                                   char key[8]; snprintf(key, sizeof(key), "s%d", k + 1);
                                   t[k] = rd.GetInt(key, 0);
                               }
                               std::string r = "{\"s1\":" + std::to_string(t[0]) +
                                               ",\"s2\":" + std::to_string(t[1]) +
                                               ",\"s3\":" + std::to_string(t[2]) +
                                               ",\"s4\":" + std::to_string(t[3]) +
                                               ",\"s5\":" + std::to_string(t[4]) +
                                               ",\"s6\":" + std::to_string(t[5]) + "}";
                               return r;
                           });

        // ---- self.otto.get_status ----
        mcp.AddTool("self.otto.get_status", "获取机器人状态 moving/idle", PropertyList(),
                           [this](const PropertyList& properties) -> ReturnValue {
                               return is_action_in_progress_ ? "moving" : "idle";
                           });

        // ---- self.battery.get_level ----
        mcp.AddTool("self.battery.get_level", "获取电池电量和充电状态", PropertyList(),
                           [](const PropertyList& properties) -> ReturnValue {
                               auto& board = Board::GetInstance();
                               int level = 0; bool charging = false, discharging = false;
                               board.GetBatteryLevel(level, charging, discharging);
                               return "{\"level\":" + std::to_string(level) +
                                      ",\"charging\":" + (charging ? "true" : "false") + "}";
                           });

        // ---- self.otto.get_ip ----
        mcp.AddTool("self.otto.get_ip", "获取WiFi IP地址", PropertyList(),
                           [](const PropertyList& properties) -> ReturnValue {
                               auto& wifi = WifiManager::GetInstance();
                               std::string ip = wifi.GetIpAddress();
                               if (ip.empty()) return "{\"ip\":\"\",\"connected\":false}";
                               return "{\"ip\":\"" + ip + "\",\"connected\":true}";
                           });

        // ---- self.otto.set_auto_gesture ----
        // 开关自主手势引擎（说话/聆听/待机时随机做动作）。觉得太活跃可关。
        mcp.AddTool(
            "self.otto.set_auto_gesture",
            "开关自主手势引擎：说话/聆听/待机时按情绪随机做头部动作。enabled:true开/false关。"
            "关闭后机器人只在被明确要求时才动。",
            PropertyList({Property("enabled", kPropertyTypeBoolean, true)}),
            [this](const PropertyList& properties) -> ReturnValue {
                bool en = properties["enabled"].value<bool>();
                SetAutoGesture(en);
                return en ? "自主手势引擎已开启" : "自主手势引擎已关闭";
            });

        ESP_LOGI(TAG, "MCP工具注册完成");
    }

    ~OttoController() {
        if (action_task_handle_ != nullptr) {
            vTaskDelete(action_task_handle_);
            action_task_handle_ = nullptr;
        }
        vQueueDelete(action_queue_);
        delete reachy_player_;
    }
};

static OttoController* g_otto_controller = nullptr;

void InitializeOttoController(const HardwareConfig& hw_config) {
    if (g_otto_controller == nullptr) {
        g_otto_controller = new OttoController(hw_config);
        ESP_LOGI(TAG, "Otto控制器已初始化并注册MCP工具");
    }
}
