#include "otto_emoji_display.h"

#include <esp_log.h>

#include <atomic>
#include <cstring>
#include <vector>

#include "assets.h"
#include "assets/lang_config.h"
#include "board.h"
#include "display/lvgl_display/emoji_collection.h"
#include "display/lvgl_display/lvgl_image.h"
#include "display/lvgl_display/lvgl_theme.h"
#include "font_awesome.h"

#define TAG "OttoEmojiDisplay"

// ---- 情绪码（供 OttoController 自主手势引擎读取）----
// 原子存储：SetEmotion 在 LVGL/主线程写，otto_action/esp_timer 任务读，无锁安全。
static std::atomic<int> g_emotion_code{0};
int OttoGetEmotionCode() { return g_emotion_code.load(std::memory_order_relaxed); }
// 把云端 emotion 字符串映射成 0..6 情绪码（未命中→0 中性）。
static int EmotionToCode(const char* e) {
    if (!e || !e[0]) return 0;
    auto eq = [&](const char* s) { return strcmp(e, s) == 0; };
    if (eq("happy") || eq("laughing") || eq("excited") || eq("proud") || eq("love") ||
        eq("cool") || eq("fun") || eq("joyful") || eq("happy_3") || eq("happy_2") || eq("happy_1"))
        return 1;
    if (eq("sad") || eq("bored") || eq("sleepy") || eq("drowsy") || eq("tired") || eq("depressed"))
        return 2;
    if (eq("angry") || eq("frustrated") || eq("annoyed") || eq("mad"))
        return 3;
    if (eq("surprised") || eq("scared") || eq("shocked") || eq("fear") || eq("surprise"))
        return 4;
    if (eq("thinking") || eq("curious") || eq("confused"))
        return 5;
    if (eq("shy") || eq("embarrassed") || eq("coy") || eq("blushing"))
        return 6;
    return 0;  // neutral / unknown / staticstate
}

OttoEmojiDisplay::OttoEmojiDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel,
                                   int width, int height, int offset_x, int offset_y, bool mirror_x,
                                   bool mirror_y, bool swap_xy)
    : SpiLcdDisplay(panel_io, panel, width, height, offset_x, offset_y, mirror_x, mirror_y,
                    swap_xy) {}

void OttoEmojiDisplay::SetupUI() {
    // Prevent duplicate calls - parent SetupUI() will also check, but check here for early return
    if (setup_ui_called_) {
        ESP_LOGW(TAG, "SetupUI() called multiple times, skipping duplicate call");
        return;
    }

    // Call parent SetupUI() first to create all lvgl objects
    SpiLcdDisplay::SetupUI();

    // 隐藏低电量弹窗 —— Otto 用电池图标变色代替大弹窗，避免遮挡内容
    if (low_battery_popup_ != nullptr) {
        lv_obj_add_flag(low_battery_popup_, LV_OBJ_FLAG_HIDDEN);
    }

    // Reachy 单眼：只有中间圆形区域可见，其余纯黑。
    // 隐藏顶栏/状态栏/聊天区，把屏幕做成纯黑底 + 居中单眼。
    DisplayLockGuard lock(this);
    lv_obj_t* screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    if (container_ != nullptr) {
        lv_obj_set_style_bg_color(container_, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(container_, LV_OPA_COVER, 0);
    }
    if (top_bar_ != nullptr) lv_obj_add_flag(top_bar_, LV_OBJ_FLAG_HIDDEN);
    if (status_bar_ != nullptr) lv_obj_add_flag(status_bar_, LV_OBJ_FLAG_HIDDEN);
    if (content_ != nullptr) lv_obj_add_flag(content_, LV_OBJ_FLAG_HIDDEN);
    if (status_label_ != nullptr) lv_obj_add_flag(status_label_, LV_OBJ_FLAG_HIDDEN);

    // emoji_box_ 拉成全屏，做眼睛的容器；隐藏默认的 AI 图标
    if (emoji_box_ != nullptr) {
        lv_obj_set_size(emoji_box_, width_, height_);
        lv_obj_align(emoji_box_, LV_ALIGN_CENTER, 0, 0);
        lv_obj_set_style_bg_opa(emoji_box_, LV_OPA_TRANSP, 0);
        lv_obj_set_style_pad_all(emoji_box_, 0, 0);
        lv_obj_set_style_border_width(emoji_box_, 0, 0);
        lv_obj_clear_flag(emoji_box_, LV_OBJ_FLAG_SCROLLABLE);
    }
    if (emoji_label_ != nullptr) lv_obj_add_flag(emoji_label_, LV_OBJ_FLAG_HIDDEN);
    if (emoji_image_ != nullptr) lv_obj_add_flag(emoji_image_, LV_OBJ_FLAG_HIDDEN);

    eye_.Create(emoji_box_, width_);
    eye_.SetStatus("standby");
    if (eye_timer_ == nullptr) {
        eye_timer_ = lv_timer_create(
            [](lv_timer_t* t) {
                auto* self = static_cast<OttoEmojiDisplay*>(lv_timer_get_user_data(t));
                if (self) self->eye_.Tick();
            },
            33, this);
    }

    // UI 对象创建完成后切换主题
    auto* dark_theme = LvglThemeManager::GetInstance().GetTheme("dark");
    if (dark_theme != nullptr) {
        SetTheme(dark_theme);
    }

    // Setup preview image after UI is initialized - release lock before calling SetEmotion
    // to avoid deadlock (SetEmotion also acquires DisplayLockGuard internally)
    {
        DisplayLockGuard lock2(this);
        lv_obj_set_size(preview_image_, width_, height_);
    }

    // 不再调用 SetEmotion：单眼就是表情，避免 GIF 覆盖眼睛。
}

void OttoEmojiDisplay::SetEmotion(const char* emotion) {
    // Reachy 单眼版：眼睛本身就是表情，禁用 GIF/图标表情覆盖。
    // 保持 emoji_image_/emoji_label_ 隐藏，避免遮挡眼睛。
    // 同时把情绪映射成情绪码存进原子变量，供 OttoController 手势引擎读取。
    g_emotion_code.store(EmotionToCode(emotion), std::memory_order_relaxed);
    DisplayLockGuard lock(this);
    if (emoji_image_ != nullptr) lv_obj_add_flag(emoji_image_, LV_OBJ_FLAG_HIDDEN);
    if (emoji_label_ != nullptr) lv_obj_add_flag(emoji_label_, LV_OBJ_FLAG_HIDDEN);
}

void OttoEmojiDisplay::SetupPreviewImage() {
    DisplayLockGuard lock(this);
    if (preview_image_ == nullptr) {
        ESP_LOGW(TAG,
                 "SetupPreviewImage called but preview_image_ is nullptr (UI not initialized yet)");
        return;
    }
    lv_obj_set_size(preview_image_, width_, height_);
}

void OttoEmojiDisplay::InitializeOttoEmojis() {
    ESP_LOGI(TAG, "Otto表情初始化将由Assets系统处理");
    // 表情初始化已移至assets系统,通过DEFAULT_EMOJI_COLLECTION=otto-gif配置
    // assets.cc会从assets分区加载GIF表情并设置到theme
    // Note: Default emotion is now set in SetupUI() after LVGL objects are created
}

LV_FONT_DECLARE(OTTO_ICON_FONT);
void OttoEmojiDisplay::SetStatus(const char* status) {
    auto lvgl_theme = static_cast<LvglTheme*>(current_theme_);
    auto text_font = lvgl_theme->text_font()->font();
    DisplayLockGuard lock(this);
    if (!status) {
        ESP_LOGE(TAG, "SetStatus: status is nullptr");
        return;
    }

    // 眼神联动：把中文状态映射成眼神关键字
    if (strcmp(status, Lang::Strings::LISTENING) == 0)
        eye_.SetStatus("listening");
    else if (strcmp(status, Lang::Strings::SPEAKING) == 0)
        eye_.SetStatus("speaking");
    else if (strcmp(status, Lang::Strings::CONNECTING) == 0)
        eye_.SetStatus("connecting");
    else if (strcmp(status, Lang::Strings::STANDBY) == 0)
        eye_.SetStatus("standby");
    else
        eye_.SetStatus("idle");

    if (strcmp(status, Lang::Strings::LISTENING) == 0) {
        lv_obj_set_style_text_font(status_label_, &OTTO_ICON_FONT, 0);
        lv_label_set_text(status_label_, "\xEF\x84\xB0");  // U+F130 麦克风图标
        lv_obj_clear_flag(status_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(network_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(battery_label_, LV_OBJ_FLAG_HIDDEN);
        return;
    } else if (strcmp(status, Lang::Strings::SPEAKING) == 0) {
        lv_obj_set_style_text_font(status_label_, &OTTO_ICON_FONT, 0);
        lv_label_set_text(status_label_, "\xEF\x80\xA8");  // U+F028 说话图标
        lv_obj_clear_flag(status_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(network_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(battery_label_, LV_OBJ_FLAG_HIDDEN);
        return;
    } else if (strcmp(status, Lang::Strings::CONNECTING) == 0) {
        lv_obj_set_style_text_font(status_label_, &OTTO_ICON_FONT, 0);
        lv_label_set_text(status_label_, "\xEF\x83\x81");  // U+F0c1 连接图标
        lv_obj_clear_flag(status_label_, LV_OBJ_FLAG_HIDDEN);
        return;
    } else if (strcmp(status, Lang::Strings::STANDBY) == 0) {
        lv_obj_set_style_text_font(status_label_, text_font, 0);
        lv_label_set_text(status_label_, "");
        lv_obj_clear_flag(status_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(network_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(battery_label_, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    lv_obj_set_style_text_font(status_label_, text_font, 0);
    lv_label_set_text(status_label_, status);
}

void OttoEmojiDisplay::SetPreviewImage(std::unique_ptr<LvglImage> image) {
    DisplayLockGuard lock(this);
    if (preview_image_ == nullptr) {
        ESP_LOGE(TAG, "Preview image is not initialized");
        return;
    }

    if (image == nullptr) {
        esp_timer_stop(preview_timer_);
        lv_obj_remove_flag(emoji_box_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(preview_image_, LV_OBJ_FLAG_HIDDEN);
        preview_image_cached_.reset();
        if (gif_controller_) {
            gif_controller_->Start();
        }
        return;
    }

    preview_image_cached_ = std::move(image);
    auto img_dsc = preview_image_cached_->image_dsc();
    // 设置图片源并显示预览图片
    lv_image_set_src(preview_image_, img_dsc);
    lv_image_set_rotation(preview_image_, 900);
    if (img_dsc->header.w > 0 && img_dsc->header.h > 0) {
        // zoom factor 1.0
        lv_image_set_scale(preview_image_, 256 * width_ / img_dsc->header.w);
    }

    // Hide emoji_box_
    if (gif_controller_) {
        gif_controller_->Stop();
    }
    lv_obj_add_flag(emoji_box_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(preview_image_, LV_OBJ_FLAG_HIDDEN);
    esp_timer_stop(preview_timer_);
    ESP_ERROR_CHECK(esp_timer_start_once(preview_timer_, PREVIEW_IMAGE_DURATION_MS * 1000));
}

void OttoEmojiDisplay::UpdateStatusBar(bool update_all) {
    // 先调用父类更新（电池图标、网络图标、时间等）
    SpiLcdDisplay::UpdateStatusBar(update_all);

    // Otto 定制：低电量时电池图标变红，而不是弹出红色弹窗
    auto& board = Board::GetInstance();
    int battery_level;
    bool charging, discharging;
    if (board.GetBatteryLevel(battery_level, charging, discharging)) {
        bool is_low = !charging && battery_level <= 19;
        auto* lvgl_theme = static_cast<LvglTheme*>(current_theme_);
        DisplayLockGuard lock(this);
        if (is_low && !battery_label_was_red_) {
            lv_obj_set_style_text_color(battery_label_, lv_color_hex(0xFF0000), 0);
            battery_label_was_red_ = true;
        } else if (!is_low && battery_label_was_red_) {
            lv_obj_set_style_text_color(battery_label_, lvgl_theme->text_color(), 0);
            battery_label_was_red_ = false;
        }
    }
}