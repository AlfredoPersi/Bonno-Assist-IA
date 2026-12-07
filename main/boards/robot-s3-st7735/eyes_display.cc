#include "eyes_display.h"

#include "application.h"
#include "bono_config_loader.h"
#include "lvgl_theme.h"

#include <esp_log.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>

#define TAG "EyesDisplay"

namespace {

constexpr int kEyeCenterY = -22;
constexpr int kSubtitleHeight = 64;
constexpr int kBlinkClosedMs = 110;
constexpr int kClosedEyeHeight = 4;

constexpr int kIdleTickMs = 50;
constexpr int kBallSize = 7;
constexpr int kBallAreaTop = 76;
constexpr int kBallAreaMargin = 4;
constexpr int kBallSpeedX = 3;
constexpr int kBallSpeedY = 2;
constexpr int kFollowBallTicks = 360;
constexpr int kLookHoldTicks = 28;
constexpr int kSnoozeCloseTicks = 50;
constexpr int kSnoozeHoldTicks = 110;
constexpr int kSnoozeOpenTicks = 20;
constexpr int kSnoozeMinOpenPercent = 10;
constexpr int kSnoozeZzzStartTick = 30;
constexpr int kSnoozeZzzStepTicks = 16;
constexpr int kCrossEyeRampTicks = 16;
constexpr int kCrossEyeHoldTicks = 70;
constexpr int kCrossEyeMaxOffset = 7;
constexpr int kCrossEyeShrinkPercent = 25;
constexpr int kGazeMaxX = 9;
constexpr int kGazeMaxDown = 5;
constexpr int kWanderTicks = 220;
constexpr int kResizeSegmentTicks = 34;
constexpr int kResizeTransitionTicks = 10;
constexpr int kReadBookTicks = 400;
constexpr int kReadLineTicks = 24;
constexpr int kReadPageTicks = 80;
constexpr int kReadFlipTicks = 8;
constexpr int kPetTicks = 440;
constexpr int kPetWalkInTicks = 140;
constexpr int kPetSitUntilTick = 300;
constexpr int kPetStartX = -26;
constexpr int kPetCenterX = 52;
constexpr int kPetExitX = 130;
constexpr int kPetBaseY = 96;
constexpr int kCookTicks = 400;
constexpr int kCookTossTicks = 36;
constexpr int kCookAirTicks = 30;
constexpr int kCookTossCount = 8;
constexpr int kCookRestY = 100;
constexpr int kCookTossHeight = 38;
constexpr int kHappyCoverBoost = 16;
constexpr int kListeningOffsetY = 22;
constexpr int kSpeakingOffsetY = -22;
constexpr int kAttentionScaleStep = 7;
constexpr int kAttentionOffsetStep = 3;

struct GazeTarget {
    int x;
    int y;
};

struct SizeKeyframe {
    int width_percent;
    int height_percent;
};

const GazeTarget kLookAroundPath[] = {{-9, 0}, {9, 0}, {0, -5}, {-9, 4}, {9, 4}, {0, 0}};
constexpr int kLookAroundSteps = sizeof(kLookAroundPath) / sizeof(kLookAroundPath[0]);

const SizeKeyframe kResizePath[] = {{100, 100}, {150, 50}, {70, 140}, {140, 135}, {55, 55}, {120, 80}, {100, 100}};
constexpr int kResizeSegments = sizeof(kResizePath) / sizeof(kResizePath[0]) - 1;

const lv_color_t kBackground = LV_COLOR_MAKE(0x00, 0x00, 0x00);
const lv_color_t kUserTextColor = LV_COLOR_MAKE(0x9A, 0xA5, 0xB1);
const lv_color_t kBallColor = LV_COLOR_MAKE(0xFF, 0xE0, 0x66);
const lv_color_t kPageColor = LV_COLOR_MAKE(0xE8, 0xE4, 0xD0);
const lv_color_t kFlipPageColor = LV_COLOR_MAKE(0xFF, 0xFF, 0xFF);
const lv_color_t kTextLineColor = LV_COLOR_MAKE(0x9A, 0x9A, 0x9A);
const lv_color_t kWoodColor = LV_COLOR_MAKE(0x8B, 0x5A, 0x2B);
const lv_color_t kCatColor = LV_COLOR_MAKE(0xFF, 0x9F, 0x43);
const lv_color_t kCatEarColor = LV_COLOR_MAKE(0xE6, 0x7E, 0x22);
const lv_color_t kCatNoseColor = LV_COLOR_MAKE(0xFF, 0x8F, 0xA3);
const lv_color_t kPanColor = LV_COLOR_MAKE(0x6B, 0x6B, 0x6B);
const lv_color_t kFlameOrange = LV_COLOR_MAKE(0xFF, 0x6B, 0x35);
const lv_color_t kFoodRawColor = LV_COLOR_MAKE(0xF4, 0xC2, 0x7A);
const lv_color_t kFoodCookedColor = LV_COLOR_MAKE(0xD0, 0x8A, 0x3C);
const lv_color_t kSteamColor = LV_COLOR_MAKE(0xB0, 0xB0, 0xB0);

lv_obj_t* CreateBlock(lv_obj_t* parent, int x, int y, int width, int height, int radius, lv_color_t color) {
    lv_obj_t* block = lv_obj_create(parent);
    lv_obj_remove_flag(block, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(block, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(block, width, height);
    lv_obj_set_pos(block, x, y);
    lv_obj_set_style_radius(block, radius, 0);
    lv_obj_set_style_bg_color(block, color, 0);
    lv_obj_set_style_bg_opa(block, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(block, 0, 0);
    lv_obj_set_style_pad_all(block, 0, 0);
    return block;
}

lv_obj_t* CreateScene(int x, int y, int width, int height) {
    lv_obj_t* scene = lv_obj_create(lv_screen_active());
    lv_obj_remove_flag(scene, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(scene, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(scene, width, height);
    lv_obj_set_pos(scene, x, y);
    lv_obj_set_style_bg_opa(scene, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(scene, 0, 0);
    lv_obj_set_style_pad_all(scene, 0, 0);
    lv_obj_add_flag(scene, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
    lv_obj_add_flag(scene, LV_OBJ_FLAG_HIDDEN);
    return scene;
}

void SetVisible(lv_obj_t* object, bool visible) {
    if (visible) {
        lv_obj_remove_flag(object, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    }
}

int Lerp(int from, int to, int percent) {
    return from + (to - from) * percent / 100;
}

struct NamedShape {
    const char* emotion;
    int width, height, radius, top_cover, top_tilt_deg, bottom_cover, gaze_x, gaze_y;
};

const NamedShape kShapes[] = {
    {"neutral", 34, 44, 12, 0, 0, 0, 0, 0},
    {"relaxed", 34, 44, 12, 10, 0, 0, 0, 0},
    {"confident", 34, 44, 12, 12, 0, 0, 0, 0},
    {"cool", 34, 44, 12, 14, 0, 0, 0, 0},
    {"sleepy", 34, 44, 12, 26, 0, 0, 0, 0},
    {"happy", 34, 42, 14, 0, 0, 16, 0, 0},
    {"laughing", 34, 40, 14, 0, 0, 22, 0, 0},
    {"funny", 34, 40, 14, 0, 0, 20, 0, 0},
    {"loving", 34, 42, 16, 0, 0, 14, 0, 0},
    {"delicious", 34, 42, 14, 0, 0, 14, 0, 0},
    {"kissy", 34, 42, 14, 0, 0, 14, 0, 0},
    {"silly", 34, 42, 14, 0, 0, 12, 4, 0},
    {"winking", 34, 42, 14, 0, 0, 12, 0, 0},
    {"sad", 34, 44, 12, 14, -22, 0, 0, 2},
    {"crying", 34, 44, 12, 16, -22, 0, 0, 3},
    {"embarrassed", 34, 44, 12, 10, -14, 0, 0, 3},
    {"angry", 36, 40, 8, 18, 22, 0, 0, 0},
    {"surprised", 38, 52, 18, 0, 0, 0, 0, 0},
    {"shocked", 40, 54, 20, 0, 0, 0, 0, 0},
    {"thinking", 34, 44, 12, 6, 0, 0, -8, -5},
    {"confused", 34, 44, 12, 4, 0, 0, 6, -4},
};

}  // namespace

EyesDisplay::~EyesDisplay() {
    DisplayLockGuard lock(this);
    if (blink_timer_ != nullptr) {
        lv_timer_delete(blink_timer_);
        blink_timer_ = nullptr;
    }
    if (idle_timer_ != nullptr) {
        lv_timer_delete(idle_timer_);
        idle_timer_ = nullptr;
    }
}

int64_t EyesDisplay::NowMs() {
    return esp_timer_get_time() / 1000;
}

const EyesDisplay::EyeShape& EyesDisplay::ShapeForEmotion(const char* emotion) {
    static EyeShape resolved;
    const NamedShape* found = &kShapes[0];
    for (const auto& candidate : kShapes) {
        if (emotion != nullptr && strcmp(candidate.emotion, emotion) == 0) {
            found = &candidate;
            break;
        }
    }
    resolved = {found->width,   found->height,       found->radius,  found->top_cover,
                found->top_tilt_deg, found->bottom_cover, found->gaze_x, found->gaze_y};
    return resolved;
}

void EyesDisplay::SetupUI() {
    if (setup_ui_called_) {
        return;
    }
    SpiLcdDisplay::SetupUI();
    config_ = LoadBonoConfig();

    DisplayLockGuard lock(this);
    lv_obj_set_style_bg_color(lv_screen_active(), kBackground, 0);
    lv_obj_add_flag(container_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(emoji_image_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(emoji_label_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_text_color(status_label_, kUserTextColor, 0);
    lv_obj_set_style_text_color(notification_label_, kUserTextColor, 0);

    shape_ = ShapeForEmotion("neutral");
    CreateEyes();
    CreateSubtitle();
    CreateProps();
    ApplyShape();
    lv_obj_add_flag(top_bar_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(status_bar_, LV_OBJ_FLAG_HIDDEN);

    last_activity_ms_ = NowMs();
    next_idle_delay_ms_ = RandomIdleDelayMs();
    blink_timer_ = lv_timer_create(OnBlinkTimer, config_.blink_max_ms, this);
    idle_timer_ = lv_timer_create(OnIdleTimer, kIdleTickMs, this);
}

void EyesDisplay::CreateProps() {
    ball_ = CreateBlock(lv_screen_active(), 0, 0, kBallSize, kBallSize, LV_RADIUS_CIRCLE, kBallColor);
    lv_obj_add_flag(ball_, LV_OBJ_FLAG_HIDDEN);

    const char* zzz_text[] = {"z", "z", "Z"};
    for (int i = 0; i < 3; ++i) {
        zzz_[i] = lv_label_create(lv_screen_active());
        lv_label_set_text(zzz_[i], zzz_text[i]);
        lv_obj_set_style_text_color(zzz_[i], lv_color_hex(config_.eye_color_rgb), 0);
        lv_obj_add_flag(zzz_[i], LV_OBJ_FLAG_HIDDEN);
    }

    CreateBookScene();
    CreatePetScene();
    CreateCookScene();
}

void EyesDisplay::StepAttention(int target_scale_percent, int target_offset_y) {
    const int scale_delta = std::clamp(target_scale_percent - attention_scale_percent_, -kAttentionScaleStep,
                                       kAttentionScaleStep);
    const int offset_delta = std::clamp(target_offset_y - attention_offset_y_, -kAttentionOffsetStep,
                                        kAttentionOffsetStep);
    if (scale_delta == 0 && offset_delta == 0) {
        return;
    }
    attention_scale_percent_ += scale_delta;
    attention_offset_y_ += offset_delta;
    ApplyShape();
}

void EyesDisplay::CreateBookScene() {
    book_scene_ = CreateScene(32, 94, 64, 26);
    CreateBlock(book_scene_, 0, 0, 31, 24, 2, kPageColor);
    CreateBlock(book_scene_, 33, 0, 31, 24, 2, kPageColor);
    CreateBlock(book_scene_, 31, 0, 2, 25, 0, kWoodColor);
    for (int line = 0; line < 3; ++line) {
        CreateBlock(book_scene_, 5, 5 + line * 6, 21, 2, 1, kTextLineColor);
        CreateBlock(book_scene_, 38, 5 + line * 6, 21, 2, 1, kTextLineColor);
    }
    book_flip_page_ = CreateBlock(book_scene_, 32, 0, 2, 24, 2, kFlipPageColor);
    lv_obj_add_flag(book_flip_page_, LV_OBJ_FLAG_HIDDEN);
}

void EyesDisplay::CreatePetScene() {
    pet_scene_ = CreateScene(kPetStartX, kPetBaseY, 28, 28);
    pet_tail_ = CreateBlock(pet_scene_, 22, 12, 4, 12, 2, kCatColor);
    CreateBlock(pet_scene_, 2, 12, 20, 14, 7, kCatColor);
    CreateBlock(pet_scene_, 3, 3, 18, 14, 7, kCatColor);
    CreateBlock(pet_scene_, 3, 0, 5, 6, 1, kCatEarColor);
    CreateBlock(pet_scene_, 16, 0, 5, 6, 1, kCatEarColor);
    CreateBlock(pet_scene_, 8, 8, 2, 3, 1, kBackground);
    CreateBlock(pet_scene_, 14, 8, 2, 3, 1, kBackground);
    CreateBlock(pet_scene_, 11, 12, 2, 2, 1, kCatNoseColor);
}

void EyesDisplay::CreateCookScene() {
    cook_scene_ = CreateScene(0, 0, LV_HOR_RES, LV_VER_RES);
    CreateBlock(cook_scene_, 30, 106, 56, 8, 4, kPanColor);
    CreateBlock(cook_scene_, 86, 108, 24, 4, 2, kWoodColor);
    for (int i = 0; i < 3; ++i) {
        flame_[i] = CreateBlock(cook_scene_, 40 + i * 14, 116, 6, 8, 3, kFlameOrange);
    }
    for (int i = 0; i < 2; ++i) {
        steam_[i] = CreateBlock(cook_scene_, 54 + i * 14, 90, 3, 8, 1, kSteamColor);
        lv_obj_add_flag(steam_[i], LV_OBJ_FLAG_HIDDEN);
    }
    food_ = CreateBlock(cook_scene_, 44, kCookRestY, 28, 6, 3, kFoodRawColor);
}

void EyesDisplay::CreateEyes() {
    auto screen = lv_screen_active();
    for (int side = 0; side < 2; ++side) {
        eye_[side] = lv_obj_create(screen);
        lv_obj_remove_flag(eye_[side], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_remove_flag(eye_[side], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(eye_[side], lv_color_hex(config_.eye_color_rgb), 0);
        lv_obj_set_style_bg_opa(eye_[side], LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(eye_[side], 0, 0);
        lv_obj_set_style_pad_all(eye_[side], 0, 0);
        lv_obj_add_flag(eye_[side], LV_OBJ_FLAG_OVERFLOW_VISIBLE);

        top_lid_[side] = lv_obj_create(eye_[side]);
        lv_obj_remove_flag(top_lid_[side], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_remove_flag(top_lid_[side], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(top_lid_[side], kBackground, 0);
        lv_obj_set_style_bg_opa(top_lid_[side], LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(top_lid_[side], 0, 0);
        lv_obj_set_style_radius(top_lid_[side], 0, 0);
        lv_obj_set_style_transform_pivot_x(top_lid_[side], lv_pct(50), 0);
        lv_obj_set_style_transform_pivot_y(top_lid_[side], lv_pct(100), 0);

        bottom_lid_[side] = lv_obj_create(eye_[side]);
        lv_obj_remove_flag(bottom_lid_[side], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_remove_flag(bottom_lid_[side], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(bottom_lid_[side], kBackground, 0);
        lv_obj_set_style_bg_opa(bottom_lid_[side], LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(bottom_lid_[side], 0, 0);
        lv_obj_set_style_radius(bottom_lid_[side], LV_RADIUS_CIRCLE, 0);
    }
}

void EyesDisplay::CreateSubtitle() {
    auto screen = lv_screen_active();

    subtitle_box_ = lv_obj_create(screen);
    lv_obj_set_size(subtitle_box_, LV_HOR_RES - 8, kSubtitleHeight);
    lv_obj_align(subtitle_box_, LV_ALIGN_BOTTOM_MID, 0, -2);
    lv_obj_set_style_bg_opa(subtitle_box_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(subtitle_box_, 0, 0);
    lv_obj_set_style_pad_all(subtitle_box_, 0, 0);
    lv_obj_set_scrollbar_mode(subtitle_box_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(subtitle_box_, LV_DIR_VER);

    subtitle_label_ = lv_label_create(subtitle_box_);
    lv_obj_set_width(subtitle_label_, LV_PCT(100));
    lv_label_set_long_mode(subtitle_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(subtitle_label_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(subtitle_label_, lv_color_hex(config_.assistant_text_color_rgb), 0);
    lv_label_set_text(subtitle_label_, "");
}

void EyesDisplay::ApplyShape() {
    const int max_eye_width = LV_HOR_RES / 2 - config_.eye_gap_px / 2 - 1;
    const int eye_width = std::clamp(shape_.width * eye_width_percent_ * attention_scale_percent_ / 10000 *
                                         config_.eye_width_percent / 100,
                                     kClosedEyeHeight, max_eye_width);
    const int open_height = std::max(kClosedEyeHeight, shape_.height * eye_openness_percent_ * attention_scale_percent_ /
                                                           10000 * config_.eye_height_percent / 100);
    const int eye_height = eyes_closed_ ? kClosedEyeHeight : open_height;
    const int gaze_x = shape_.gaze_x + idle_gaze_x_ + activity_gaze_x_;
    const int gaze_y = shape_.gaze_y + activity_gaze_y_;
    const int bottom_cover = shape_.bottom_lid_cover + bottom_cover_boost_;

    for (int side = 0; side < 2; ++side) {
        const int direction = side == 0 ? -1 : 1;
        const int center_x = direction * (config_.eye_gap_px / 2 + eye_width / 2) + gaze_x - direction * cross_eye_offset_;

        lv_obj_set_size(eye_[side], eye_width, eye_height);
        lv_obj_set_style_radius(eye_[side], std::min({shape_.radius, eye_height / 2, eye_width / 2}), 0);
        lv_obj_align(eye_[side], LV_ALIGN_CENTER, center_x, kEyeCenterY + gaze_y + attention_offset_y_);

        const int lid_width = eye_width * 2;
        const int lid_height = open_height;
        lv_obj_set_size(top_lid_[side], lid_width, lid_height);
        lv_obj_set_pos(top_lid_[side], -eye_width / 2, shape_.top_lid_cover - lid_height);
        lv_obj_set_style_transform_rotation(top_lid_[side], direction * shape_.top_lid_tilt_deg * 10, 0);
        lv_obj_set_style_bg_opa(top_lid_[side],
                                shape_.top_lid_cover > 0 ? LV_OPA_COVER : LV_OPA_TRANSP, 0);

        const int bottom_width = eye_width * 2;
        const int bottom_height = open_height * 2;
        lv_obj_set_size(bottom_lid_[side], bottom_width, bottom_height);
        lv_obj_set_pos(bottom_lid_[side], (eye_width - bottom_width) / 2, open_height - bottom_cover);
        lv_obj_set_style_bg_opa(bottom_lid_[side], bottom_cover > 0 ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
}

void EyesDisplay::OnBlinkTimer(lv_timer_t* timer) {
    static_cast<EyesDisplay*>(lv_timer_get_user_data(timer))->StepBlinkCycle();
}

void EyesDisplay::StepBlinkCycle() {
    if (eyes_closed_) {
        eyes_closed_ = false;
        ApplyShape();
        const uint32_t span = config_.blink_max_ms > config_.blink_min_ms ? config_.blink_max_ms - config_.blink_min_ms : 0;
        lv_timer_set_period(blink_timer_, config_.blink_min_ms + (span > 0 ? esp_random() % span : 0));
        return;
    }

    const uint32_t roll = esp_random() % 3;
    idle_gaze_x_ = roll == 0 ? -5 : (roll == 1 ? 5 : 0);
    eyes_closed_ = true;
    ApplyShape();
    lv_timer_set_period(blink_timer_, kBlinkClosedMs);
}

bool EyesDisplay::SetEmotion(const char* emotion) {
    if (eye_[0] == nullptr) {
        return false;
    }
    DisplayLockGuard lock(this);
    RegisterUserActivity();
    neutral_ = emotion == nullptr || strcmp(emotion, "neutral") == 0;
    shape_ = ShapeForEmotion(emotion);
    eyes_closed_ = false;
    ApplyShape();
    return true;
}

int EyesDisplay::RandomIdleDelayMs() const {
    const int span_ms = config_.idle_delay_max_ms - config_.idle_delay_min_ms;
    if (span_ms <= 0) {
        return config_.idle_delay_min_ms;
    }
    return config_.idle_delay_min_ms + static_cast<int>(esp_random() % span_ms);
}

void EyesDisplay::OnIdleTimer(lv_timer_t* timer) {
    static_cast<EyesDisplay*>(lv_timer_get_user_data(timer))->StepIdle();
}

void EyesDisplay::RegisterUserActivity() {
    StopIdleActivity();
    last_activity_ms_ = NowMs();
    next_idle_delay_ms_ = RandomIdleDelayMs();
}

void EyesDisplay::StopIdleActivity() {
    duration_accumulator_ = 0;
    if (activity_ == IdleActivity::kNone) {
        return;
    }
    activity_ = IdleActivity::kNone;
    activity_tick_ = 0;
    activity_gaze_x_ = 0;
    activity_gaze_y_ = 0;
    cross_eye_offset_ = 0;
    eye_openness_percent_ = 100;
    eye_width_percent_ = 100;
    bottom_cover_boost_ = 0;
    HideAllProps();
    if (subtitle_hidden_by_activity_) {
        if (!subtitle_hidden_by_listening_) {
            lv_obj_remove_flag(subtitle_box_, LV_OBJ_FLAG_HIDDEN);
        }
        subtitle_hidden_by_activity_ = false;
    }
    ApplyShape();
}

void EyesDisplay::HideAllProps() {
    lv_obj_add_flag(ball_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(book_scene_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(pet_scene_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(cook_scene_, LV_OBJ_FLAG_HIDDEN);
    UpdateZzz(0);
}

void EyesDisplay::HideSubtitleForActivity() {
    lv_obj_add_flag(subtitle_box_, LV_OBJ_FLAG_HIDDEN);
    subtitle_hidden_by_activity_ = true;
}

void EyesDisplay::UpdateZzz(int visible_count) {
    static const int kBaseX[] = {88, 98, 108};
    static const int kBaseY[] = {50, 36, 20};
    for (int i = 0; i < 3; ++i) {
        SetVisible(zzz_[i], i < visible_count);
        lv_obj_set_pos(zzz_[i], kBaseX[i], kBaseY[i] - (activity_tick_ / 6 + i) % 3);
    }
}

void EyesDisplay::StartRandomActivity() {
    const IdleActivity options[] = {IdleActivity::kLookAround, IdleActivity::kFollowBall, IdleActivity::kSnooze,
                                    IdleActivity::kCrossEyes,  IdleActivity::kWander,     IdleActivity::kResizeEyes,
                                    IdleActivity::kReadBook,   IdleActivity::kPet,        IdleActivity::kCook};
    IdleActivity enabled[sizeof(options) / sizeof(options[0])];
    int enabled_count = 0;
    for (size_t i = 0; i < sizeof(options) / sizeof(options[0]); ++i) {
        if ((config_.activities_mask >> i) & 1) {
            enabled[enabled_count++] = options[i];
        }
    }
    if (enabled_count == 0) {
        return;
    }
    activity_ = enabled[esp_random() % enabled_count];
    activity_tick_ = 0;
    duration_accumulator_ = 0;
    wander_next_change_tick_ = 0;

    switch (activity_) {
        case IdleActivity::kFollowBall:
            ball_x_ = kBallAreaMargin + static_cast<int>(esp_random() % 90);
            ball_y_ = kBallAreaTop + static_cast<int>(esp_random() % 30);
            ball_dx_ = (esp_random() % 2 == 0) ? kBallSpeedX : -kBallSpeedX;
            ball_dy_ = (esp_random() % 2 == 0) ? kBallSpeedY : -kBallSpeedY;
            HideSubtitleForActivity();
            lv_obj_set_pos(ball_, ball_x_, ball_y_);
            lv_obj_remove_flag(ball_, LV_OBJ_FLAG_HIDDEN);
            break;
        case IdleActivity::kReadBook:
            HideSubtitleForActivity();
            lv_obj_remove_flag(book_scene_, LV_OBJ_FLAG_HIDDEN);
            break;
        case IdleActivity::kPet:
            pet_x_ = kPetStartX;
            HideSubtitleForActivity();
            lv_obj_remove_flag(pet_scene_, LV_OBJ_FLAG_HIDDEN);
            break;
        case IdleActivity::kCook:
            HideSubtitleForActivity();
            lv_obj_remove_flag(cook_scene_, LV_OBJ_FLAG_HIDDEN);
            break;
        default:
            break;
    }
}

void EyesDisplay::StepIdle() {
    const int64_t now = NowMs();
    const auto device_state = Application::GetInstance().GetDeviceState();
    const bool device_idle = device_state == kDeviceStateIdle;
    const bool listening = device_state == kDeviceStateListening;
    const bool speaking = device_state == kDeviceStateSpeaking;
    StepAttention(listening ? config_.listening_scale_percent : (speaking ? config_.speaking_scale_percent : 100),
                  listening ? kListeningOffsetY : (speaking ? kSpeakingOffsetY : 0));
    if (listening && activity_ != IdleActivity::kNone) {
        RegisterUserActivity();
    }
    if (listening && !subtitle_hidden_by_listening_) {
        subtitle_hidden_by_listening_ = true;
        lv_label_set_text(subtitle_label_, "");
        lv_obj_add_flag(subtitle_box_, LV_OBJ_FLAG_HIDDEN);
    } else if (!listening && subtitle_hidden_by_listening_) {
        subtitle_hidden_by_listening_ = false;
        if (!subtitle_hidden_by_activity_) {
            lv_obj_remove_flag(subtitle_box_, LV_OBJ_FLAG_HIDDEN);
        }
    }
    if (listening || (speaking && attention_scale_percent_ != 100)) {
        return;
    }
    if (!device_idle && activity_ != IdleActivity::kNone) {
        RegisterUserActivity();
        return;
    }
    if (activity_ == IdleActivity::kNone) {
        const bool can_start = config_.idle_enabled && config_.activities_mask != 0 && device_idle && neutral_ &&
                               !eyes_closed_ && now - last_activity_ms_ >= next_idle_delay_ms_;
        if (can_start) {
            StartRandomActivity();
            ESP_LOGI(TAG, "Idle activity started: %d", static_cast<int>(activity_));
        }
        return;
    }

    bool still_running = true;
    const int percent = std::max(1, config_.idle_duration_percent);
    duration_accumulator_ += 100;
    while (still_running && duration_accumulator_ >= percent) {
        duration_accumulator_ -= percent;
        still_running = StepActiveActivity();
    }

    if (!still_running) {
        StopIdleActivity();
        last_activity_ms_ = now;
        next_idle_delay_ms_ = RandomIdleDelayMs();
    }
}

bool EyesDisplay::StepActiveActivity() {
    switch (activity_) {
        case IdleActivity::kLookAround:
            return StepLookAround();
        case IdleActivity::kFollowBall:
            return StepFollowBall();
        case IdleActivity::kSnooze:
            return StepSnooze();
        case IdleActivity::kCrossEyes:
            return StepCrossEyes();
        case IdleActivity::kWander:
            return StepWander();
        case IdleActivity::kResizeEyes:
            return StepResizeEyes();
        case IdleActivity::kReadBook:
            return StepReadBook();
        case IdleActivity::kPet:
            return StepPet();
        case IdleActivity::kCook:
            return StepCook();
        case IdleActivity::kNone:
            return false;
    }
    return false;
}

bool EyesDisplay::StepLookAround() {
    const int target_index = activity_tick_ / kLookHoldTicks;
    if (target_index >= kLookAroundSteps) {
        return false;
    }
    if (activity_tick_ % kLookHoldTicks == 0) {
        activity_gaze_x_ = kLookAroundPath[target_index].x;
        activity_gaze_y_ = kLookAroundPath[target_index].y;
        ApplyShape();
    }
    ++activity_tick_;
    return true;
}

bool EyesDisplay::StepFollowBall() {
    const int max_x = LV_HOR_RES - kBallAreaMargin - kBallSize;
    const int max_y = LV_VER_RES - kBallAreaMargin - kBallSize;

    ball_x_ += ball_dx_;
    ball_y_ += ball_dy_;
    if (ball_x_ <= kBallAreaMargin) {
        ball_x_ = kBallAreaMargin;
        ball_dx_ = std::abs(ball_dx_);
    } else if (ball_x_ >= max_x) {
        ball_x_ = max_x;
        ball_dx_ = -std::abs(ball_dx_);
    }
    if (ball_y_ <= kBallAreaTop) {
        ball_y_ = kBallAreaTop;
        ball_dy_ = std::abs(ball_dy_);
    } else if (ball_y_ >= max_y) {
        ball_y_ = max_y;
        ball_dy_ = -std::abs(ball_dy_);
    }
    lv_obj_set_pos(ball_, ball_x_, ball_y_);

    const int ball_offset_from_center = ball_x_ + kBallSize / 2 - LV_HOR_RES / 2;
    activity_gaze_x_ = std::clamp(ball_offset_from_center / 6, -kGazeMaxX, kGazeMaxX);
    activity_gaze_y_ = std::clamp((ball_y_ - kBallAreaTop) / 8, 0, kGazeMaxDown);
    ApplyShape();

    return ++activity_tick_ < kFollowBallTicks;
}

bool EyesDisplay::StepSnooze() {
    constexpr int kClosedUntil = kSnoozeCloseTicks;
    constexpr int kHeldUntil = kClosedUntil + kSnoozeHoldTicks;
    constexpr int kTotalTicks = kHeldUntil + kSnoozeOpenTicks;
    constexpr int kOpenRange = 100 - kSnoozeMinOpenPercent;

    const int tick = activity_tick_++;
    if (tick >= kTotalTicks) {
        return false;
    }
    if (tick < kClosedUntil) {
        eye_openness_percent_ = 100 - kOpenRange * tick / kSnoozeCloseTicks;
    } else if (tick < kHeldUntil) {
        eye_openness_percent_ = kSnoozeMinOpenPercent;
    } else {
        eye_openness_percent_ =
            kSnoozeMinOpenPercent + kOpenRange * (tick - kHeldUntil) / kSnoozeOpenTicks;
    }

    const bool zzz_active = tick >= kSnoozeZzzStartTick && tick < kHeldUntil;
    UpdateZzz(zzz_active ? (tick - kSnoozeZzzStartTick) / kSnoozeZzzStepTicks % 4 : 0);
    ApplyShape();
    return true;
}

bool EyesDisplay::StepCrossEyes() {
    constexpr int kRampUpUntil = kCrossEyeRampTicks;
    constexpr int kHeldUntil = kRampUpUntil + kCrossEyeHoldTicks;
    constexpr int kTotalTicks = kHeldUntil + kCrossEyeRampTicks;

    const int tick = activity_tick_++;
    if (tick >= kTotalTicks) {
        return false;
    }
    if (tick < kRampUpUntil) {
        cross_eye_offset_ = kCrossEyeMaxOffset * tick / kCrossEyeRampTicks;
    } else if (tick < kHeldUntil) {
        cross_eye_offset_ = kCrossEyeMaxOffset;
    } else {
        cross_eye_offset_ = kCrossEyeMaxOffset * (kTotalTicks - tick) / kCrossEyeRampTicks;
    }
    eye_width_percent_ = 100 - kCrossEyeShrinkPercent * cross_eye_offset_ / kCrossEyeMaxOffset;
    eye_openness_percent_ = eye_width_percent_;
    ApplyShape();
    return true;
}

bool EyesDisplay::StepWander() {
    const int tick = activity_tick_++;
    if (tick >= kWanderTicks) {
        return false;
    }
    if (tick >= wander_next_change_tick_) {
        activity_gaze_x_ = static_cast<int>(esp_random() % 25) - 12;
        activity_gaze_y_ = static_cast<int>(esp_random() % 15) - 8;
        wander_next_change_tick_ = tick + 4 + static_cast<int>(esp_random() % 8);
        ApplyShape();
    }
    return true;
}

bool EyesDisplay::StepResizeEyes() {
    const int tick = activity_tick_++;
    const int segment = tick / kResizeSegmentTicks;
    if (segment >= kResizeSegments) {
        return false;
    }
    const int phase = std::min(tick % kResizeSegmentTicks, kResizeTransitionTicks);
    const int progress_percent = phase * 100 / kResizeTransitionTicks;
    const SizeKeyframe& from = kResizePath[segment];
    const SizeKeyframe& to = kResizePath[segment + 1];
    eye_width_percent_ = Lerp(from.width_percent, to.width_percent, progress_percent);
    eye_openness_percent_ = Lerp(from.height_percent, to.height_percent, progress_percent);
    ApplyShape();
    return true;
}

bool EyesDisplay::StepReadBook() {
    const int tick = activity_tick_++;
    if (tick >= kReadBookTicks) {
        return false;
    }
    const int page_phase = tick % kReadPageTicks;
    const int flip_start = kReadPageTicks - kReadFlipTicks;
    const bool flipping = page_phase >= flip_start;

    if (flipping) {
        const int flip_step = page_phase - flip_start;
        const int half = kReadFlipTicks / 2;
        const int flip_width = (flip_step < half ? flip_step : kReadFlipTicks - flip_step) * 16 / half + 2;
        lv_obj_set_size(book_flip_page_, flip_width, 24);
        lv_obj_set_pos(book_flip_page_, 32 - flip_width / 2, 0);
        activity_gaze_x_ = 7;
    } else {
        activity_gaze_x_ = -7 + (page_phase % kReadLineTicks) * 14 / kReadLineTicks;
    }
    SetVisible(book_flip_page_, flipping);

    activity_gaze_y_ = kGazeMaxDown;
    eye_openness_percent_ = 70;
    ApplyShape();
    return true;
}

bool EyesDisplay::StepPet() {
    const int tick = activity_tick_++;
    if (tick >= kPetTicks) {
        return false;
    }

    int hop_offset = 0;
    if (tick < kPetWalkInTicks) {
        pet_x_ = kPetStartX + (kPetCenterX - kPetStartX) * tick / kPetWalkInTicks;
        hop_offset = (tick / 4) % 2;
    } else if (tick < kPetSitUntilTick) {
        pet_x_ = kPetCenterX;
        const int hop_phase = (tick - kPetWalkInTicks) % 40;
        hop_offset = hop_phase < 10 ? (hop_phase < 5 ? hop_phase : 10 - hop_phase) * 2 : 0;
    } else {
        pet_x_ = kPetCenterX + (kPetExitX - kPetCenterX) * (tick - kPetSitUntilTick) / (kPetTicks - kPetSitUntilTick);
        hop_offset = (tick / 4) % 2;
    }

    lv_obj_set_pos(pet_scene_, pet_x_, kPetBaseY - hop_offset);
    lv_obj_set_y(pet_tail_, (tick / 5) % 2 == 0 ? 12 : 8);

    const bool near_pet = tick >= kPetWalkInTicks - 10 && tick < kPetSitUntilTick + 10;
    bottom_cover_boost_ = near_pet ? kHappyCoverBoost : 0;
    activity_gaze_x_ = std::clamp(static_cast<int>(pet_x_ + 14 - LV_HOR_RES / 2) / 6, -kGazeMaxX, kGazeMaxX);
    activity_gaze_y_ = kGazeMaxDown;
    ApplyShape();
    return true;
}

bool EyesDisplay::StepCook() {
    const int tick = activity_tick_++;
    if (tick >= kCookTicks) {
        return false;
    }

    for (int i = 0; i < 3; ++i) {
        const int flame_height = 6 + ((tick / 3 + i) % 3) * 2;
        lv_obj_set_size(flame_[i], 6, flame_height);
        lv_obj_set_y(flame_[i], 124 - flame_height);
    }

    const int toss_ticks = kCookTossCount * kCookTossTicks;
    if (tick < toss_ticks) {
        const int phase = tick % kCookTossTicks;
        const int air = std::min(phase, kCookAirTicks);
        const int lift = kCookTossHeight * 4 * air * (kCookAirTicks - air) / (kCookAirTicks * kCookAirTicks);
        const bool mid_air = phase > 8 && phase < 22;
        const int food_height = mid_air ? 3 : 6;
        const int food_y = kCookRestY - lift + (6 - food_height);

        if (phase == 0) {
            lv_obj_set_style_bg_color(food_, (tick / kCookTossTicks) % 2 == 0 ? kFoodRawColor : kFoodCookedColor, 0);
        }
        lv_obj_set_size(food_, 28, food_height);
        lv_obj_set_y(food_, food_y);
        activity_gaze_y_ = kGazeMaxDown - (kCookRestY - food_y) * 9 / kCookTossHeight;
        bottom_cover_boost_ = 0;
    } else {
        lv_obj_set_style_bg_color(food_, kFoodCookedColor, 0);
        lv_obj_set_size(food_, 28, 6);
        lv_obj_set_y(food_, kCookRestY);
        for (int i = 0; i < 2; ++i) {
            lv_obj_remove_flag(steam_[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_y(steam_[i], 96 - (tick / 3 + i * 5) % 14);
        }
        activity_gaze_y_ = kGazeMaxDown - 1;
        bottom_cover_boost_ = kHappyCoverBoost;
    }
    activity_gaze_x_ = 0;
    ApplyShape();
    return true;
}

void EyesDisplay::SetChatMessage(const char* role, const char* content) {
    if (subtitle_label_ == nullptr) {
        return;
    }
    DisplayLockGuard lock(this);
    RegisterUserActivity();
    const bool from_user = role != nullptr && strcmp(role, "user") == 0;
    lv_obj_set_style_text_color(subtitle_label_, from_user ? kUserTextColor : lv_color_hex(config_.assistant_text_color_rgb), 0);
    lv_label_set_text(subtitle_label_, content != nullptr ? content : "");
    lv_obj_scroll_to_y(subtitle_box_, LV_COORD_MAX, LV_ANIM_OFF);
}

void EyesDisplay::ClearChatMessages() {
    if (subtitle_label_ == nullptr) {
        return;
    }
    DisplayLockGuard lock(this);
    RegisterUserActivity();
    lv_label_set_text(subtitle_label_, "");
}

void EyesDisplay::RemoveChatMessage(const char*, const char*) {
    ClearChatMessages();
}
