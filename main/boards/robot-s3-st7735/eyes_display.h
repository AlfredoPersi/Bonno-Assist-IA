#ifndef _EYES_DISPLAY_H_
#define _EYES_DISPLAY_H_

#include "bono_config_parser.h"
#include "display/lcd_display.h"

class EyesDisplay : public SpiLcdDisplay {
public:
    using SpiLcdDisplay::SpiLcdDisplay;
    ~EyesDisplay();

    void SetupUI() override;
    bool SetEmotion(const char* emotion) override;
    void SetChatMessage(const char* role, const char* content) override;
    void ClearChatMessages() override;
    void RemoveChatMessage(const char* role, const char* content) override;

private:
    enum class IdleActivity {
        kNone,
        kLookAround,
        kFollowBall,
        kSnooze,
        kCrossEyes,
        kWander,
        kResizeEyes,
        kReadBook,
        kPet,
        kCook
    };

    struct EyeShape {
        int width;
        int height;
        int radius;
        int top_lid_cover;
        int top_lid_tilt_deg;
        int bottom_lid_cover;
        int gaze_x;
        int gaze_y;
    };

    struct EyeGeometry {
        int width;
        int open_height;
        int radius;
        int center_x[2];
        int center_y;
        int top_cover;
        int top_tilt_deg;
        int bottom_cover;
    };

    struct Eased {
        int shown = 0;
        int target = 0;
    };

    struct Fade {
        int shown_percent = 0;
        int target_percent = 0;
    };

    lv_obj_t* eye_[2] = {nullptr, nullptr};
    lv_obj_t* top_lid_[2] = {nullptr, nullptr};
    lv_obj_t* bottom_lid_[2] = {nullptr, nullptr};
    lv_obj_t* subtitle_box_ = nullptr;
    lv_obj_t* subtitle_label_ = nullptr;
    lv_obj_t* ball_ = nullptr;
    lv_obj_t* zzz_[3] = {nullptr, nullptr, nullptr};
    lv_obj_t* book_scene_ = nullptr;
    lv_obj_t* book_flip_page_ = nullptr;
    lv_obj_t* pet_scene_ = nullptr;
    lv_obj_t* pet_tail_ = nullptr;
    lv_obj_t* cook_scene_ = nullptr;
    lv_obj_t* flame_[3] = {nullptr, nullptr, nullptr};
    lv_obj_t* steam_[2] = {nullptr, nullptr};
    lv_obj_t* food_ = nullptr;
    lv_timer_t* blink_timer_ = nullptr;
    lv_timer_t* idle_timer_ = nullptr;
    lv_timer_t* motion_timer_ = nullptr;
    EyeGeometry target_geometry_{};
    EyeGeometry shown_geometry_{};
    bool geometry_initialized_ = false;
    int blink_openness_percent_ = 100;
    int blink_target_percent_ = 100;
    bool laughing_ = false;
    int laugh_tick_ = 0;
    int laugh_offset_y_ = 0;
    BonoConfig config_ = BonoConfigDefaults();
    EyeShape shape_{};
    int idle_gaze_x_ = 0;
    bool eyes_closed_ = false;

    IdleActivity activity_ = IdleActivity::kNone;
    int activity_tick_ = 0;
    int activity_gaze_x_ = 0;
    int activity_gaze_y_ = 0;
    int cross_eye_offset_ = 0;
    int eye_openness_percent_ = 100;
    int eye_width_percent_ = 100;
    int bottom_cover_boost_ = 0;
    int wander_next_change_tick_ = 0;
    int ball_x_ = 0;
    int ball_y_ = 0;
    int ball_dx_ = 0;
    int ball_dy_ = 0;
    int pet_x_ = 0;
    Eased ball_view_x_;
    Eased ball_view_y_;
    Eased zzz_view_y_[3];
    Eased flip_view_w_;
    Eased flip_view_x_;
    Eased pet_view_x_;
    Eased pet_view_y_;
    Eased pet_tail_view_y_;
    Eased flame_view_y_[3];
    Eased flame_view_h_[3];
    Eased food_view_y_;
    Eased food_view_h_;
    Eased food_cooked_percent_;
    Eased steam_view_y_[2];
    Fade ball_fade_;
    Fade zzz_fade_[3];
    Fade book_fade_;
    Fade flip_fade_;
    Fade pet_fade_;
    Fade cook_fade_;
    Fade steam_fade_[2];
    Fade subtitle_fade_{100, 100};
    bool subtitle_clear_pending_ = false;
    int attention_scale_percent_ = 100;
    int attention_offset_y_ = 0;
    bool neutral_ = true;
    bool subtitle_hidden_by_activity_ = false;
    bool subtitle_hidden_by_listening_ = false;
    int64_t last_activity_ms_ = 0;
    int64_t next_idle_delay_ms_ = 0;
    int duration_accumulator_ = 0;

    static const EyeShape& ShapeForEmotion(const char* emotion);
    static void OnBlinkTimer(lv_timer_t* timer);
    static void OnIdleTimer(lv_timer_t* timer);
    static void OnMotionTimer(lv_timer_t* timer);
    static int64_t NowMs();

    void CreateEyes();
    void CreateSubtitle();
    void CreateProps();
    void CreateBookScene();
    void CreatePetScene();
    void CreateCookScene();
    void ApplyShape();
    EyeGeometry ComputeTargetGeometry() const;
    void RenderGeometry();
    void StepMotion();
    void StepProps();
    void StepFades();
    void ApplyFood();
    void UpdateSubtitleFade();
    void StepBlinkCycle();

    void RegisterUserActivity();
    int RandomIdleDelayMs() const;
    void StepIdle();
    bool StepActiveActivity();
    void StartRandomActivity();
    void StopIdleActivity();
    void HideAllProps();
    void HideSubtitleForActivity();
    void UpdateZzz(int visible_count);
    void StepAttention(int target_scale_percent, int target_offset_y);

    bool StepLookAround();
    bool StepFollowBall();
    bool StepSnooze();
    bool StepCrossEyes();
    bool StepWander();
    bool StepResizeEyes();
    bool StepReadBook();
    bool StepPet();
    bool StepCook();
};

#endif  // _EYES_DISPLAY_H_
