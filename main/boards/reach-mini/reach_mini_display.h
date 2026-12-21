#pragma once

#include "display/lcd_display.h"
#include "reachy_eye.h"

// 情绪码：ReachMiniDisplay::SetEmotion 把云端 emotion 字符串映射成整数码，
// 存进原子变量，供 MotionController 的自主手势引擎读取（线程安全，无锁）。
//   0=中性/未知 1=开心/积极 2=难过/低落 3=生气 4=惊讶/害怕 5=思考/好奇 6=害羞
int GetEmotionCode();

/**
 * @brief FlashReachMini 单眼表情显示类
 * 继承 SpiLcdDisplay，提供 Reachy 风格单眼 LVGL 绘制与摄像头预览
 */
class ReachMiniDisplay : public SpiLcdDisplay {
   public:
    ReachMiniDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel, int width,
                     int height, int offset_x, int offset_y, bool mirror_x, bool mirror_y,
                     bool swap_xy);

    virtual ~ReachMiniDisplay() = default;
    virtual void SetStatus(const char* status) override;
    virtual void SetEmotion(const char* emotion) override;  // 单眼即表情，禁用 GIF 覆盖
    virtual void SetPreviewImage(std::unique_ptr<LvglImage> image) override;
    virtual void SetupUI() override;
    virtual void UpdateStatusBar(bool update_all = false) override;

   private:
    void SetupPreviewImage();
    bool battery_label_was_red_ = false;
    ReachyEye eye_;
    lv_timer_t* eye_timer_ = nullptr;
};
