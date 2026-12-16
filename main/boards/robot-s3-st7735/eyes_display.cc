#include "eyes_display.h"
#include "bono_clock.h"

#include "application.h"
#include "bono_config_loader.h"
#include "lvgl_theme.h"

#include <esp_log.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>

#define TAG "EyesDisplay"

namespace {

constexpr int kEyeCenterY = -22;
constexpr int kSubtitleHeight = 64;
constexpr int kBlinkClosedMs = 150;
constexpr int kMotionTickMs = 25;
constexpr int kMotionEasePercent = 40;
constexpr int kPropEasePercent = 50;
constexpr int kFadeStepPercent = 15;
constexpr int kSteamFadeOutStep = 12;
constexpr int kSteamCycleSteps = 14;
constexpr int kBlinkStepPercent = 34;
constexpr int kLaughSteps = 12;
constexpr int kClosedEyeHeight = 4;

constexpr int kIdleTickMs = 50;
constexpr int kBallSize = 10;
constexpr int kBallAreaMargin = 4;
constexpr int kBallDodgeShrinkPercent = 55;
constexpr int kBallDodgeClearance = 4;
constexpr int kDodgeEdgeMargin = 2;
constexpr int kBallLaughPeriodTicks = 120;
constexpr int kBallLaughTicks = 30;
constexpr int kWanderTiltPercent = 150;
constexpr int kBallSpeedX = 6;
constexpr int kBallSpeedY = 4;
constexpr int kBallDodgeLookaheadTicks = 3;
constexpr int kBallDodgeReleaseMargin = 6;
constexpr int kNoDodge = -1;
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

constexpr int kParticleEasePercent = 18;
constexpr int kClockCellPitch = 7;
constexpr int kClockCellSize = 6;
constexpr int kClockDigitWidth = 3 * kClockCellPitch;
constexpr int kClockDigitGap = 4;
constexpr int kClockStartX = 10;
constexpr int kClockTopY = 46;
constexpr int kClockFormStartTick = 4;
constexpr int kClockStaggerTicks = 12;
constexpr int kClockHoldEndTick = 150;
constexpr int kClockEyesBackTick = 166;
constexpr int kClockParticlesFadeTick = 176;
constexpr int kClockEndTick = 196;
constexpr int kInfoEyeShrinkPercent = 30;
constexpr int kWeatherEyeScalePercent = 45;
constexpr int kWeatherEyeOffsetY = -24;
constexpr int kWeatherGazeHoldTicks = 14;
constexpr int kWeatherFadeOutTick = 236;
constexpr int kWeatherEyesBackTick = 240;
constexpr int kWeatherEndTick = 262;
constexpr int kTempCellPitch = 5;
constexpr int kTempCellSize = 4;
constexpr int kTempStartX = 66;
constexpr int kTempTopY = 40;
constexpr int kTempDigitGap = 4;
constexpr int kWeatherIconX = 6;
constexpr int kWeatherIconY = 36;
constexpr int kWeatherIconSize = 56;
constexpr int kRayAngleStepDeg = 2;
constexpr int kCloudBobPeriodTicks = 20;
constexpr int kDropPeriodTicks = 24;
constexpr int kFlakePeriodTicks = 36;
constexpr int kPrecipitationTop = 40;
constexpr int kPrecipitationTravel = 20;
constexpr int kBoltPeriodTicks = 24;
constexpr int kBoltOnTicks = 8;

const int kWeatherGazePath[] = {-4, 0, 5, 0};
const uint16_t kDigitFont[10] = {0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF};

enum WeatherGroup {
    kGroupSun = 1,
    kGroupSmallSun = 2,
    kGroupCloud = 4,
    kGroupDarkCloud = 8,
    kGroupDrops = 16,
    kGroupFlakes = 32,
    kGroupBolt = 64,
    kGroupFog = 128
};

const int kLaughOffsets[kLaughSteps] = {0, -1, -2, -2, -1, 0, 1, 2, 2, 1, 0, 0};

const int kZzzBaseX[] = {88, 98, 108};
const int kZzzBaseY[] = {50, 36, 20};
constexpr int kZzzSizes[] = {8, 10, 13};
constexpr int kZzzThickness = 3;
constexpr int kZzzDotStep = 2;

int EaseTowardPercent(int current, int target, int percent) {
    const int delta = target - current;
    if (delta == 0) {
        return current;
    }
    const int step = delta * percent / 100;
    return current + (step != 0 ? step : (delta > 0 ? 1 : -1));
}

int EaseToward(int current, int target) {
    return EaseTowardPercent(current, target, kMotionEasePercent);
}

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
const lv_color_t kSunYellow = LV_COLOR_MAKE(0xFF, 0xD2, 0x3F);
const lv_color_t kRayColor = LV_COLOR_MAKE(0xFF, 0xB3, 0x47);
const lv_color_t kCloudLight = LV_COLOR_MAKE(0xE6, 0xEB, 0xF0);
const lv_color_t kCloudDark = LV_COLOR_MAKE(0x9A, 0xA5, 0xB1);
const lv_color_t kDropBlue = LV_COLOR_MAKE(0x4F, 0xA3, 0xFF);
const lv_color_t kFlakeWhite = LV_COLOR_MAKE(0xFF, 0xFF, 0xFF);
const lv_color_t kBoltYellow = LV_COLOR_MAKE(0xFF, 0xE1, 0x4D);
const lv_color_t kFogLine = LV_COLOR_MAKE(0xB8, 0xC4, 0xD0);
const lv_color_t kTempColor = LV_COLOR_MAKE(0xFF, 0xFF, 0xFF);
const lv_color_t kMaxColor = LV_COLOR_MAKE(0xFF, 0x8A, 0x4C);
const lv_color_t kMinColor = LV_COLOR_MAKE(0x6E, 0xC1, 0xFF);
const lv_color_t kHumidityColor = LV_COLOR_MAKE(0x4F, 0xD8, 0xFF);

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
    lv_obj_set_style_opa(scene, LV_OPA_TRANSP, 0);
    return scene;
}

void HideTransparent(lv_obj_t* object) {
    lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_opa(object, LV_OPA_TRANSP, 0);
}

int Lerp(int from, int to, int percent) {
    return from + (to - from) * percent / 100;
}

struct CellPosition {
    int x;
    int y;
};

void AppendDigitCells(int digit, int origin_x, int origin_y, int pitch, CellPosition* cells, int& count) {
    for (int row = 0; row < 5; ++row) {
        for (int column = 0; column < 3; ++column) {
            if ((kDigitFont[digit] >> (14 - (row * 3 + column))) & 1) {
                cells[count++] = {origin_x + column * pitch, origin_y + row * pitch};
            }
        }
    }
}

int BuildClockCells(int hour, int minute, CellPosition* cells) {
    int count = 0;
    int x = kClockStartX;
    AppendDigitCells(hour / 10, x, kClockTopY, kClockCellPitch, cells, count);
    x += kClockDigitWidth + kClockDigitGap;
    AppendDigitCells(hour % 10, x, kClockTopY, kClockCellPitch, cells, count);
    x += kClockDigitWidth + kClockDigitGap;
    cells[count++] = {x, kClockTopY + kClockCellPitch};
    cells[count++] = {x, kClockTopY + 3 * kClockCellPitch};
    x += kClockCellPitch + kClockDigitGap;
    AppendDigitCells(minute / 10, x, kClockTopY, kClockCellPitch, cells, count);
    x += kClockDigitWidth + kClockDigitGap;
    AppendDigitCells(minute % 10, x, kClockTopY, kClockCellPitch, cells, count);
    return count;
}

int BuildTemperatureCells(int temperature, CellPosition* cells, int& end_x) {
    int count = 0;
    int x = kTempStartX;
    const int magnitude = std::min(99, std::abs(temperature));
    if (temperature < 0) {
        cells[count++] = {x, kTempTopY + 2 * kTempCellPitch};
        cells[count++] = {x + kTempCellPitch, kTempTopY + 2 * kTempCellPitch};
        x += 2 * kTempCellPitch + kTempDigitGap;
    }
    if (magnitude >= 10) {
        AppendDigitCells(magnitude / 10, x, kTempTopY, kTempCellPitch, cells, count);
        x += 3 * kTempCellPitch + kTempDigitGap;
    }
    AppendDigitCells(magnitude % 10, x, kTempTopY, kTempCellPitch, cells, count);
    end_x = x + 3 * kTempCellPitch;
    return count;
}

int GroupsForKind(WeatherKind kind) {
    switch (kind) {
        case WeatherKind::kSunny:
            return kGroupSun;
        case WeatherKind::kPartlyCloudy:
            return kGroupSmallSun | kGroupCloud;
        case WeatherKind::kCloudy:
            return kGroupCloud;
        case WeatherKind::kFog:
            return kGroupCloud | kGroupFog;
        case WeatherKind::kRain:
            return kGroupCloud | kGroupDarkCloud | kGroupDrops;
        case WeatherKind::kStorm:
            return kGroupCloud | kGroupDarkCloud | kGroupBolt;
        case WeatherKind::kSnow:
            return kGroupCloud | kGroupDarkCloud | kGroupFlakes;
    }
    return kGroupCloud;
}

int PrecipitationOpacityPercent(int phase, int period) {
    return std::clamp(std::min(phase * 25, (period - 1 - phase) * 25), 0, 100);
}

std::string AsciiOnly(const std::string& text, size_t max_length) {
    std::string clean;
    for (unsigned char c : text) {
        if (c >= 0x20 && c < 0x7F && clean.size() < max_length) {
            clean += static_cast<char>(c);
        }
    }
    return clean;
}

void SetHidden(lv_obj_t* object, bool hidden) {
    if (hidden) {
        lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_remove_flag(object, LV_OBJ_FLAG_HIDDEN);
    }
}

lv_obj_t* CreateInfoLabel(lv_obj_t* parent, int x, int y, lv_color_t color) {
    lv_obj_t* label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(label, color, 0);
    lv_obj_set_pos(label, x, y);
    lv_label_set_text(label, "");
    return label;
}

bool EaseProp(int& shown, int target) {
    const int before = shown;
    shown = EaseTowardPercent(shown, target, kPropEasePercent);
    return shown != before;
}

void SetFadeTarget(lv_obj_t* object, int& target_percent, bool visible) {
    target_percent = visible ? 100 : 0;
    if (visible && lv_obj_has_flag(object, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_remove_flag(object, LV_OBJ_FLAG_HIDDEN);
    }
}

void StepFade(lv_obj_t* object, int& shown_percent, int target_percent) {
    if (shown_percent != target_percent) {
        shown_percent += std::clamp(target_percent - shown_percent, -kFadeStepPercent, kFadeStepPercent);
        lv_obj_set_style_opa(object, shown_percent * LV_OPA_COVER / 100, 0);
    }
    if (shown_percent == 0 && target_percent == 0 && !lv_obj_has_flag(object, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    }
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
    if (motion_timer_ != nullptr) {
        lv_timer_delete(motion_timer_);
        motion_timer_ = nullptr;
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
    motion_timer_ = lv_timer_create(OnMotionTimer, kMotionTickMs, this);
}

void EyesDisplay::CreateProps() {
    ball_ = CreateBlock(lv_screen_active(), 0, 0, kBallSize, kBallSize, LV_RADIUS_CIRCLE, kBallColor);
    HideTransparent(ball_);

    const lv_color_t zzz_color = lv_color_hex(config_.eye_color_rgb);
    for (int i = 0; i < 3; ++i) {
        const int size = kZzzSizes[i];
        const int span = size - kZzzThickness;
        zzz_[i] = CreateScene(kZzzBaseX[i], kZzzBaseY[i], size, size);
        HideTransparent(zzz_[i]);
        CreateBlock(zzz_[i], 0, 0, size, kZzzThickness, kZzzThickness / 2, zzz_color);
        CreateBlock(zzz_[i], 0, span, size, kZzzThickness, kZzzThickness / 2, zzz_color);
        int dot = 0;
        for (; dot <= span; dot += kZzzDotStep) {
            CreateBlock(zzz_[i], span - dot, dot, kZzzThickness, kZzzThickness, LV_RADIUS_CIRCLE, zzz_color);
        }
        if (dot - kZzzDotStep != span) {
            CreateBlock(zzz_[i], 0, span, kZzzThickness, kZzzThickness, LV_RADIUS_CIRCLE, zzz_color);
        }
        zzz_view_y_[i] = {kZzzBaseY[i], kZzzBaseY[i]};
    }

    CreateBookScene();
    CreatePetScene();
    CreateCookScene();
    CreateInfoScene();
    CreateWeatherScene();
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
    HideTransparent(book_flip_page_);
    flip_view_w_ = {2, 2};
    flip_view_x_ = {31, 31};
    lv_obj_set_pos(book_flip_page_, 31, 0);
}

void EyesDisplay::CreatePetScene() {
    pet_scene_ = CreateScene(kPetStartX, kPetBaseY, 28, 28);
    pet_tail_ = CreateBlock(pet_scene_, 22, 12, 4, 12, 2, kCatColor);
    pet_view_x_ = {kPetStartX, kPetStartX};
    pet_view_y_ = {kPetBaseY, kPetBaseY};
    pet_tail_view_y_ = {12, 12};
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
        flame_view_y_[i] = {116, 116};
        flame_view_h_[i] = {8, 8};
    }
    for (int i = 0; i < 2; ++i) {
        steam_[i] = CreateBlock(cook_scene_, 54 + i * 14, 90, 3, 8, 1, kSteamColor);
        HideTransparent(steam_[i]);
        steam_view_y_[i] = {90, 90};
    }
    food_ = CreateBlock(cook_scene_, 44, kCookRestY, 28, 6, 3, kFoodRawColor);
    food_view_y_ = {kCookRestY, kCookRestY};
    food_view_h_ = {6, 6};
    food_cooked_percent_ = {0, 0};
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
        lv_obj_set_style_transform_pivot_x(eye_[side], lv_pct(50), 0);
        lv_obj_set_style_transform_pivot_y(eye_[side], lv_pct(50), 0);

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

EyesDisplay::EyeGeometry EyesDisplay::ComputeTargetGeometry() const {
    const int max_eye_width = LV_HOR_RES / 2 - config_.eye_gap_px / 2 - 1;
    EyeGeometry geometry{};
    geometry.width = std::clamp(shape_.width * eye_width_percent_ * attention_scale_percent_ / 10000 *
                                    info_eye_scale_percent_ / 100 * config_.eye_width_percent / 100,
                                kClosedEyeHeight, max_eye_width);
    geometry.open_height = std::max(kClosedEyeHeight, shape_.height * eye_openness_percent_ * attention_scale_percent_ /
                                                          10000 * info_eye_scale_percent_ / 100 *
                                                          config_.eye_height_percent / 100);
    geometry.radius = shape_.radius;
    const int gaze_x = shape_.gaze_x + idle_gaze_x_ + activity_gaze_x_;
    const int gaze_y = shape_.gaze_y + activity_gaze_y_ + info_gaze_y_;
    for (int side = 0; side < 2; ++side) {
        const int direction = side == 0 ? -1 : 1;
        geometry.center_x[side] =
            direction * (config_.eye_gap_px / 2 + geometry.width / 2) + gaze_x - direction * cross_eye_offset_;
    }
    geometry.center_y = kEyeCenterY + gaze_y + attention_offset_y_ + info_offset_y_;
    geometry.top_cover = shape_.top_lid_cover;
    geometry.top_tilt_deg = shape_.top_lid_tilt_deg;
    geometry.bottom_cover = shape_.bottom_lid_cover + bottom_cover_boost_;
    geometry.rotation_deg = activity_tilt_deg_;
    return geometry;
}

void EyesDisplay::ApplyShape() {
    target_geometry_ = ComputeTargetGeometry();
    blink_target_percent_ = eyes_closed_ ? 0 : 100;
    if (!geometry_initialized_) {
        shown_geometry_ = target_geometry_;
        blink_openness_percent_ = blink_target_percent_;
        geometry_initialized_ = true;
        RenderGeometry();
    }
}

void EyesDisplay::RenderGeometry() {
    const EyeGeometry& geometry = shown_geometry_;
    const int eye_height =
        kClosedEyeHeight + (geometry.open_height - kClosedEyeHeight) * blink_openness_percent_ / 100;
    const int center_y = geometry.center_y + laugh_offset_y_;

    for (int side = 0; side < 2; ++side) {
        const int direction = side == 0 ? -1 : 1;

        lv_obj_set_size(eye_[side], geometry.width, eye_height);
        lv_obj_set_style_radius(eye_[side], std::min({geometry.radius, eye_height / 2, geometry.width / 2}), 0);
        lv_obj_align(eye_[side], LV_ALIGN_CENTER, geometry.center_x[side], center_y);
        lv_obj_set_style_transform_rotation(eye_[side], geometry.rotation_deg * 10, 0);

        const int lid_width = geometry.width * 2;
        const int lid_height = geometry.open_height;
        lv_obj_set_size(top_lid_[side], lid_width, lid_height);
        lv_obj_set_pos(top_lid_[side], -geometry.width / 2, geometry.top_cover - lid_height);
        lv_obj_set_style_transform_rotation(top_lid_[side], direction * geometry.top_tilt_deg * 10, 0);
        lv_obj_set_style_bg_opa(top_lid_[side], geometry.top_cover > 0 ? LV_OPA_COVER : LV_OPA_TRANSP, 0);

        const int bottom_width = geometry.width * 2;
        const int bottom_height = geometry.open_height * 2;
        lv_obj_set_size(bottom_lid_[side], bottom_width, bottom_height);
        lv_obj_set_pos(bottom_lid_[side], (geometry.width - bottom_width) / 2,
                       geometry.open_height - geometry.bottom_cover);
        lv_obj_set_style_bg_opa(bottom_lid_[side], geometry.bottom_cover > 0 ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
}

void EyesDisplay::OnMotionTimer(lv_timer_t* timer) {
    static_cast<EyesDisplay*>(lv_timer_get_user_data(timer))->StepMotion();
}

void EyesDisplay::StepMotion() {
    if (!geometry_initialized_) {
        return;
    }
    bool changed = false;

    const EyeGeometry before = shown_geometry_;
    shown_geometry_.width = EaseToward(shown_geometry_.width, target_geometry_.width);
    shown_geometry_.open_height = EaseToward(shown_geometry_.open_height, target_geometry_.open_height);
    shown_geometry_.radius = EaseToward(shown_geometry_.radius, target_geometry_.radius);
    shown_geometry_.center_x[0] = EaseToward(shown_geometry_.center_x[0], target_geometry_.center_x[0]);
    shown_geometry_.center_x[1] = EaseToward(shown_geometry_.center_x[1], target_geometry_.center_x[1]);
    shown_geometry_.center_y = EaseToward(shown_geometry_.center_y, target_geometry_.center_y);
    shown_geometry_.top_cover = EaseToward(shown_geometry_.top_cover, target_geometry_.top_cover);
    shown_geometry_.top_tilt_deg = EaseToward(shown_geometry_.top_tilt_deg, target_geometry_.top_tilt_deg);
    shown_geometry_.bottom_cover = EaseToward(shown_geometry_.bottom_cover, target_geometry_.bottom_cover);
    shown_geometry_.rotation_deg = EaseToward(shown_geometry_.rotation_deg, target_geometry_.rotation_deg);
    changed = std::memcmp(&before, &shown_geometry_, sizeof(EyeGeometry)) != 0;

    const int blink_delta = std::clamp(blink_target_percent_ - blink_openness_percent_, -kBlinkStepPercent,
                                       kBlinkStepPercent);
    if (blink_delta != 0) {
        blink_openness_percent_ += blink_delta;
        changed = true;
    }

    const int laugh_offset = laughing_ ? kLaughOffsets[laugh_tick_++ % kLaughSteps] : 0;
    if (laugh_offset != laugh_offset_y_) {
        laugh_offset_y_ = laugh_offset;
        changed = true;
    }

    if (changed) {
        RenderGeometry();
    }

    StepProps();
    StepFades();
}

void EyesDisplay::StepProps() {
    const bool ball_moved = EaseProp(ball_view_x_.shown, ball_view_x_.target) |
                            EaseProp(ball_view_y_.shown, ball_view_y_.target);
    if (ball_moved) {
        lv_obj_set_pos(ball_, ball_view_x_.shown, ball_view_y_.shown);
    }

    for (int i = 0; i < 3; ++i) {
        if (EaseProp(zzz_view_y_[i].shown, zzz_view_y_[i].target)) {
            lv_obj_set_y(zzz_[i], zzz_view_y_[i].shown);
        }
    }

    const bool flip_moved = EaseProp(flip_view_w_.shown, flip_view_w_.target) |
                            EaseProp(flip_view_x_.shown, flip_view_x_.target);
    if (flip_moved) {
        lv_obj_set_size(book_flip_page_, flip_view_w_.shown, 24);
        lv_obj_set_pos(book_flip_page_, flip_view_x_.shown, 0);
    }

    const bool pet_moved = EaseProp(pet_view_x_.shown, pet_view_x_.target) |
                           EaseProp(pet_view_y_.shown, pet_view_y_.target);
    if (pet_moved) {
        lv_obj_set_pos(pet_scene_, pet_view_x_.shown, pet_view_y_.shown);
    }
    if (EaseProp(pet_tail_view_y_.shown, pet_tail_view_y_.target)) {
        lv_obj_set_y(pet_tail_, pet_tail_view_y_.shown);
    }

    for (int i = 0; i < 3; ++i) {
        const bool flame_moved = EaseProp(flame_view_y_[i].shown, flame_view_y_[i].target) |
                                 EaseProp(flame_view_h_[i].shown, flame_view_h_[i].target);
        if (flame_moved) {
            lv_obj_set_size(flame_[i], 6, flame_view_h_[i].shown);
            lv_obj_set_y(flame_[i], flame_view_y_[i].shown);
        }
    }

    const bool food_changed = EaseProp(food_view_y_.shown, food_view_y_.target) |
                              EaseProp(food_view_h_.shown, food_view_h_.target) |
                              EaseProp(food_cooked_percent_.shown, food_cooked_percent_.target);
    if (food_changed) {
        ApplyFood();
    }

    for (int i = 0; i < 2; ++i) {
        if (EaseProp(steam_view_y_[i].shown, steam_view_y_[i].target)) {
            lv_obj_set_y(steam_[i], steam_view_y_[i].shown);
        }
    }
    StepInfoProps();
}

void EyesDisplay::StepFades() {
    StepFade(ball_, ball_fade_.shown_percent, ball_fade_.target_percent);
    for (int i = 0; i < 3; ++i) {
        StepFade(zzz_[i], zzz_fade_[i].shown_percent, zzz_fade_[i].target_percent);
    }
    StepFade(book_scene_, book_fade_.shown_percent, book_fade_.target_percent);
    StepFade(book_flip_page_, flip_fade_.shown_percent, flip_fade_.target_percent);
    StepFade(pet_scene_, pet_fade_.shown_percent, pet_fade_.target_percent);
    StepFade(cook_scene_, cook_fade_.shown_percent, cook_fade_.target_percent);
    for (int i = 0; i < 2; ++i) {
        StepFade(steam_[i], steam_fade_[i].shown_percent, steam_fade_[i].target_percent);
    }
    StepFade(info_scene_, info_fade_.shown_percent, info_fade_.target_percent);
    StepFade(weather_scene_, weather_fade_.shown_percent, weather_fade_.target_percent);
    for (int i = 0; i < 2; ++i) {
        StepFade(eye_[i], eye_fade_[i].shown_percent, eye_fade_[i].target_percent);
        StepFade(bolt_[i], bolt_fade_[i].shown_percent, bolt_fade_[i].target_percent);
    }
    StepFade(subtitle_box_, subtitle_fade_.shown_percent, subtitle_fade_.target_percent);
    if (subtitle_clear_pending_ && subtitle_fade_.shown_percent == 0) {
        subtitle_clear_pending_ = false;
        lv_label_set_text(subtitle_label_, "");
    }
}

void EyesDisplay::ApplyFood() {
    const int cooked = food_cooked_percent_.shown;
    lv_obj_set_size(food_, 28, food_view_h_.shown);
    lv_obj_set_y(food_, food_view_y_.shown);
    lv_obj_set_style_bg_color(food_,
                              lv_color_make(Lerp(kFoodRawColor.red, kFoodCookedColor.red, cooked),
                                            Lerp(kFoodRawColor.green, kFoodCookedColor.green, cooked),
                                            Lerp(kFoodRawColor.blue, kFoodCookedColor.blue, cooked)),
                              0);
}

void EyesDisplay::UpdateSubtitleFade() {
    SetFadeTarget(subtitle_box_, subtitle_fade_.target_percent,
                  !subtitle_hidden_by_activity_ && !subtitle_hidden_by_listening_ && !subtitle_hidden_by_info_);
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
    laughing_ = emotion != nullptr && strcmp(emotion, "laughing") == 0;
    laugh_tick_ = 0;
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
    activity_tilt_deg_ = 0;
    dodge_direction_ = kNoDodge;
    eye_openness_percent_ = 100;
    eye_width_percent_ = 100;
    bottom_cover_boost_ = 0;
    if (activity_laughing_) {
        activity_laughing_ = false;
        laughing_ = false;
        shape_ = ShapeForEmotion("neutral");
    }
    HideAllProps();
    if (subtitle_hidden_by_activity_) {
        subtitle_hidden_by_activity_ = false;
        UpdateSubtitleFade();
    }
    ApplyShape();
}

void EyesDisplay::HideAllProps() {
    SetFadeTarget(ball_, ball_fade_.target_percent, false);
    SetFadeTarget(book_scene_, book_fade_.target_percent, false);
    SetFadeTarget(book_flip_page_, flip_fade_.target_percent, false);
    SetFadeTarget(pet_scene_, pet_fade_.target_percent, false);
    SetFadeTarget(cook_scene_, cook_fade_.target_percent, false);
    for (int i = 0; i < 2; ++i) {
        SetFadeTarget(steam_[i], steam_fade_[i].target_percent, false);
    }
    UpdateZzz(0);
}

void EyesDisplay::HideSubtitleForActivity() {
    subtitle_hidden_by_activity_ = true;
    UpdateSubtitleFade();
}

void EyesDisplay::UpdateZzz(int visible_count) {
    for (int i = 0; i < 3; ++i) {
        SetFadeTarget(zzz_[i], zzz_fade_[i].target_percent, i < visible_count);
        zzz_view_y_[i].target = kZzzBaseY[i] - (activity_tick_ / 6 + i) % 3;
    }
}

void EyesDisplay::StartRandomActivity() {
    const IdleActivity options[] = {IdleActivity::kLookAround, IdleActivity::kFollowBall, IdleActivity::kSnooze,
                                    IdleActivity::kCrossEyes,  IdleActivity::kWander,     IdleActivity::kResizeEyes,
                                    IdleActivity::kReadBook,   IdleActivity::kPet,        IdleActivity::kCook,
                                    IdleActivity::kClock};
    IdleActivity enabled[sizeof(options) / sizeof(options[0])];
    int enabled_count = 0;
    int clock_hour = 0;
    int clock_minute = 0;
    const bool clock_available = LocalTimeOfDay(clock_hour, clock_minute);
    for (size_t i = 0; i < sizeof(options) / sizeof(options[0]); ++i) {
        if (options[i] == IdleActivity::kClock && !clock_available) {
            continue;
        }
        if ((config_.activities_mask >> i) & 1) {
            enabled[enabled_count++] = options[i];
        }
    }
    if (enabled_count == 0) {
        return;
    }
    const IdleActivity chosen = enabled[esp_random() % enabled_count];
    if (chosen == IdleActivity::kClock) {
        StartClock(clock_hour, clock_minute);
        return;
    }
    activity_ = chosen;
    activity_tick_ = 0;
    duration_accumulator_ = 0;
    wander_next_change_tick_ = 0;

    switch (activity_) {
        case IdleActivity::kFollowBall:
            ball_x_ = kBallAreaMargin + static_cast<int>(esp_random() % (LV_HOR_RES - 2 * kBallAreaMargin - kBallSize));
            ball_y_ = kBallAreaMargin + static_cast<int>(esp_random() % (LV_VER_RES - 2 * kBallAreaMargin - kBallSize));
            ball_dx_ = (esp_random() % 2 == 0) ? kBallSpeedX : -kBallSpeedX;
            ball_dy_ = (esp_random() % 2 == 0) ? kBallSpeedY : -kBallSpeedY;
            eye_width_percent_ = kBallDodgeShrinkPercent;
            eye_openness_percent_ = kBallDodgeShrinkPercent;
            dodge_direction_ = kNoDodge;
            HideSubtitleForActivity();
            ball_view_x_ = {ball_x_, ball_x_};
            ball_view_y_ = {ball_y_, ball_y_};
            lv_obj_set_pos(ball_, ball_x_, ball_y_);
            SetFadeTarget(ball_, ball_fade_.target_percent, true);
            break;
        case IdleActivity::kReadBook:
            HideSubtitleForActivity();
            SetFadeTarget(book_scene_, book_fade_.target_percent, true);
            break;
        case IdleActivity::kPet:
            pet_x_ = kPetStartX;
            pet_view_x_ = {kPetStartX, kPetStartX};
            pet_view_y_ = {kPetBaseY, kPetBaseY};
            pet_tail_view_y_ = {12, 12};
            lv_obj_set_pos(pet_scene_, kPetStartX, kPetBaseY);
            lv_obj_set_y(pet_tail_, 12);
            HideSubtitleForActivity();
            SetFadeTarget(pet_scene_, pet_fade_.target_percent, true);
            break;
        case IdleActivity::kCook:
            food_view_y_ = {kCookRestY, kCookRestY};
            food_view_h_ = {6, 6};
            food_cooked_percent_ = {0, 0};
            ApplyFood();
            for (int i = 0; i < 2; ++i) {
                steam_fade_[i] = {0, 0};
                HideTransparent(steam_[i]);
            }
            HideSubtitleForActivity();
            SetFadeTarget(cook_scene_, cook_fade_.target_percent, true);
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
    const bool info_active = info_mode_ != InfoMode::kNone;
    StepAttention(listening && !info_active ? config_.listening_scale_percent
                                            : (speaking && !info_active ? config_.speaking_scale_percent : 100),
                  listening && !info_active ? kListeningOffsetY : (speaking && !info_active ? kSpeakingOffsetY : 0));
    if (listening && activity_ != IdleActivity::kNone) {
        RegisterUserActivity();
    }
    if (listening && !subtitle_hidden_by_listening_) {
        subtitle_hidden_by_listening_ = true;
        subtitle_clear_pending_ = true;
        UpdateSubtitleFade();
    } else if (!listening && subtitle_hidden_by_listening_) {
        subtitle_hidden_by_listening_ = false;
        if (subtitle_clear_pending_) {
            subtitle_clear_pending_ = false;
            lv_label_set_text(subtitle_label_, "");
        }
        UpdateSubtitleFade();
    }
    if (info_active) {
        StepInfo(listening, speaking);
        return;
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
        case IdleActivity::kClock:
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
    if (ball_y_ <= kBallAreaMargin) {
        ball_y_ = kBallAreaMargin;
        ball_dy_ = std::abs(ball_dy_);
    } else if (ball_y_ >= max_y) {
        ball_y_ = max_y;
        ball_dy_ = -std::abs(ball_dy_);
    }
    ball_view_x_.target = ball_x_;
    ball_view_y_.target = ball_y_;

    const EyeGeometry size = ComputeTargetGeometry();
    const int half_pair_width = config_.eye_gap_px / 2 + size.width;
    const int half_height = size.open_height / 2;
    const int home_x = LV_HOR_RES / 2;
    const int home_y = LV_VER_RES / 2 + kEyeCenterY;
    const int limit_x = std::max(0, static_cast<int>(LV_HOR_RES / 2) - kDodgeEdgeMargin - half_pair_width);
    const int min_gaze_y = kDodgeEdgeMargin + half_height - LV_VER_RES / 2 - kEyeCenterY;
    const int max_gaze_y = LV_VER_RES / 2 - kDodgeEdgeMargin - half_height - kEyeCenterY;

    const int ball_center_x = ball_x_ + kBallSize / 2;
    const int ball_center_y = ball_y_ + kBallSize / 2;
    const int ahead_x = std::clamp(ball_center_x + ball_dx_ * kBallDodgeLookaheadTicks, kBallSize / 2,
                                   static_cast<int>(LV_HOR_RES) - kBallSize / 2);
    const int ahead_y = std::clamp(ball_center_y + ball_dy_ * kBallDodgeLookaheadTicks, kBallSize / 2,
                                   static_cast<int>(LV_VER_RES) - kBallSize / 2);
    const int reach = kBallSize / 2 + kBallDodgeClearance + (dodge_direction_ != kNoDodge ? kBallDodgeReleaseMargin : 0);
    const int zone_left = std::min(ball_center_x, ahead_x) - reach;
    const int zone_right = std::max(ball_center_x, ahead_x) + reach;
    const int zone_top = std::min(ball_center_y, ahead_y) - reach;
    const int zone_bottom = std::max(ball_center_y, ahead_y) + reach;
    const bool in_path = zone_left < home_x + half_pair_width && zone_right > home_x - half_pair_width &&
                         zone_top < home_y + half_height && zone_bottom > home_y - half_height;

    int gaze_x = 0;
    int gaze_y = 0;
    if (!in_path) {
        dodge_direction_ = kNoDodge;
    } else {
        // Directions: 0 left, 1 right, 2 up, 3 down.
        const int wanted[4] = {zone_left - half_pair_width - home_x, zone_right + half_pair_width - home_x,
                               zone_top - half_height - home_y, zone_bottom + half_height - home_y};
        const int low[4] = {-limit_x, -limit_x, min_gaze_y, min_gaze_y};
        const int high[4] = {limit_x, limit_x, max_gaze_y, max_gaze_y};
        const auto cut_off = [&](int i) { return std::abs(wanted[i] - std::clamp(wanted[i], low[i], high[i])); };
        int best = dodge_direction_;
        if (best == kNoDodge || cut_off(best) != 0) {
            best = 0;
            for (int i = 1; i < 4; ++i) {
                if (cut_off(i) * 1000 + std::abs(wanted[i]) < cut_off(best) * 1000 + std::abs(wanted[best])) {
                    best = i;
                }
            }
        }
        dodge_direction_ = best;
        const int shift = std::clamp(wanted[best], low[best], high[best]);
        (best < 2 ? gaze_x : gaze_y) = shift;
    }
    activity_gaze_x_ = gaze_x;
    activity_gaze_y_ = gaze_y;

    const bool should_laugh = activity_tick_ % kBallLaughPeriodTicks >= kBallLaughPeriodTicks - kBallLaughTicks;
    if (should_laugh != activity_laughing_) {
        activity_laughing_ = should_laugh;
        laughing_ = should_laugh;
        laugh_tick_ = 0;
        shape_ = ShapeForEmotion(should_laugh ? "laughing" : "neutral");
    }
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
        activity_tilt_deg_ = activity_gaze_x_ * kWanderTiltPercent / 100;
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
        flip_view_w_.target = flip_width;
        flip_view_x_.target = 32 - flip_width / 2;
        if (flip_fade_.shown_percent == 0) {
            flip_view_w_.shown = flip_view_w_.target;
            flip_view_x_.shown = flip_view_x_.target;
            lv_obj_set_size(book_flip_page_, flip_view_w_.shown, 24);
            lv_obj_set_pos(book_flip_page_, flip_view_x_.shown, 0);
        }
        activity_gaze_x_ = 7;
    } else {
        activity_gaze_x_ = -7 + (page_phase % kReadLineTicks) * 14 / kReadLineTicks;
    }
    SetFadeTarget(book_flip_page_, flip_fade_.target_percent, flipping);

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

    pet_view_x_.target = pet_x_;
    pet_view_y_.target = kPetBaseY - hop_offset;
    pet_tail_view_y_.target = (tick / 5) % 2 == 0 ? 12 : 8;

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
        flame_view_h_[i].target = flame_height;
        flame_view_y_[i].target = 124 - flame_height;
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
            food_cooked_percent_.target = (tick / kCookTossTicks) % 2 == 0 ? 0 : 100;
        }
        food_view_h_.target = food_height;
        food_view_y_.target = food_y;
        activity_gaze_y_ = kGazeMaxDown - (kCookRestY - food_y) * 9 / kCookTossHeight;
        bottom_cover_boost_ = 0;
    } else {
        food_cooked_percent_.target = 100;
        food_view_h_.target = 6;
        food_view_y_.target = kCookRestY;
        for (int i = 0; i < 2; ++i) {
            const int cycle_step = (tick / 3 + i * 5) % kSteamCycleSteps;
            steam_view_y_[i].target = 96 - cycle_step;
            if (steam_fade_[i].shown_percent == 0) {
                steam_view_y_[i].shown = steam_view_y_[i].target;
                lv_obj_set_y(steam_[i], steam_view_y_[i].shown);
            }
            SetFadeTarget(steam_[i], steam_fade_[i].target_percent, cycle_step < kSteamFadeOutStep);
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
    subtitle_clear_pending_ = false;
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

void EyesDisplay::CreateInfoScene() {
    info_scene_ = CreateScene(0, 0, LV_HOR_RES, LV_VER_RES);
    for (int i = 0; i < kInfoParticleMax; ++i) {
        particle_[i] = CreateBlock(info_scene_, 0, 0, kClockCellSize, kClockCellSize, 1, kTempColor);
        lv_obj_add_flag(particle_[i], LV_OBJ_FLAG_HIDDEN);
    }
}

void EyesDisplay::CreateWeatherScene() {
    weather_scene_ = CreateScene(0, 0, LV_HOR_RES, LV_VER_RES);
    const auto part = [this](int x, int y, int width, int height, int radius, lv_color_t color) {
        return CreateBlock(weather_scene_, kWeatherIconX + x, kWeatherIconY + y, width, height, radius, color);
    };
    for (int i = 0; i < 4; ++i) {
        ray_[i] = part(26, 4, 4, 48, 2, kRayColor);
        lv_obj_set_style_transform_pivot_x(ray_[i], lv_pct(50), 0);
        lv_obj_set_style_transform_pivot_y(ray_[i], lv_pct(50), 0);
    }
    sun_disc_ = part(11, 11, 34, 34, LV_RADIUS_CIRCLE, kBackground);
    sun_core_ = part(15, 15, 26, 26, LV_RADIUS_CIRCLE, kSunYellow);
    small_sun_ = part(2, 6, 24, 24, LV_RADIUS_CIRCLE, kSunYellow);
    cloud_[0] = part(6, 22, 46, 16, 8, kCloudLight);
    cloud_[1] = part(12, 10, 20, 20, LV_RADIUS_CIRCLE, kCloudLight);
    cloud_[2] = part(26, 6, 26, 26, LV_RADIUS_CIRCLE, kCloudLight);
    for (int i = 0; i < 3; ++i) {
        drop_[i] = part(14 + 12 * i, kPrecipitationTop, 3, 8, 2, kDropBlue);
        flake_[i] = part(14 + 12 * i, kPrecipitationTop, 5, 5, LV_RADIUS_CIRCLE, kFlakeWhite);
        fog_[i] = part(10 + (i % 2) * 6, 40 + 8 * i, 36, 4, 2, kFogLine);
    }
    bolt_[0] = part(27, 38, 6, 13, 1, kBoltYellow);
    bolt_[1] = part(22, 48, 6, 13, 1, kBoltYellow);
    for (int i = 0; i < 2; ++i) {
        lv_obj_set_style_transform_pivot_x(bolt_[i], lv_pct(50), 0);
        lv_obj_set_style_transform_pivot_y(bolt_[i], lv_pct(50), 0);
        lv_obj_set_style_transform_rotation(bolt_[i], 250, 0);
    }
    degree_outer_ = CreateBlock(weather_scene_, 0, kTempTopY, 8, 8, LV_RADIUS_CIRCLE, kTempColor);
    degree_inner_ = CreateBlock(weather_scene_, 0, kTempTopY + 2, 4, 4, LV_RADIUS_CIRCLE, kBackground);
    humidity_drop_ = CreateBlock(weather_scene_, 64, 95, 8, 8, LV_RADIUS_CIRCLE, kHumidityColor);
    humidity_tip_ = CreateBlock(weather_scene_, 65, 91, 5, 5, 1, kHumidityColor);
    lv_obj_set_style_transform_pivot_x(humidity_tip_, lv_pct(50), 0);
    lv_obj_set_style_transform_pivot_y(humidity_tip_, lv_pct(50), 0);
    lv_obj_set_style_transform_rotation(humidity_tip_, 450, 0);
    max_label_ = CreateInfoLabel(weather_scene_, 62, 70, kMaxColor);
    min_label_ = CreateInfoLabel(weather_scene_, 94, 70, kMinColor);
    humidity_label_ = CreateInfoLabel(weather_scene_, 76, 90, kHumidityColor);
    place_label_ = CreateInfoLabel(weather_scene_, 0, 108, kUserTextColor);
    lv_obj_set_width(place_label_, LV_HOR_RES);
    lv_obj_set_style_text_align(place_label_, LV_TEXT_ALIGN_CENTER, 0);
    ray_angle_ = {0, 0};
    cloud_bob_ = {0, 0};
}

void EyesDisplay::BeginInfo(InfoMode mode) {
    RegisterUserActivity();
    info_mode_ = mode;
    info_tick_ = 0;
    info_saw_speaking_ = false;
    subtitle_hidden_by_info_ = true;
    UpdateSubtitleFade();
}

void EyesDisplay::FinishInfo() {
    info_mode_ = InfoMode::kNone;
    info_tick_ = 0;
    info_eye_scale_percent_ = 100;
    info_offset_y_ = 0;
    info_gaze_y_ = 0;
    SetEyesVisible(true);
    SetFadeTarget(info_scene_, info_fade_.target_percent, false);
    SetFadeTarget(weather_scene_, weather_fade_.target_percent, false);
    subtitle_hidden_by_info_ = false;
    UpdateSubtitleFade();
    ApplyShape();
    last_activity_ms_ = NowMs();
    next_idle_delay_ms_ = RandomIdleDelayMs();
}

void EyesDisplay::SetEyesVisible(bool visible) {
    for (int i = 0; i < 2; ++i) {
        SetFadeTarget(eye_[i], eye_fade_[i].target_percent, visible);
    }
}

bool EyesDisplay::LocalTimeOfDay(int& hour, int& minute) const {
    const time_t seconds = time(nullptr);
    if (seconds < kMinValidEpoch) {
        return false;
    }
    struct tm parts {};
    gmtime_r(&seconds, &parts);
    hour = parts.tm_hour;
    minute = parts.tm_min;
    return true;
}

void EyesDisplay::ShowClock(int hour, int minute) {
    DisplayLockGuard lock(this);
    StartClock(hour, minute);
}

void EyesDisplay::StartClock(int hour, int minute) {
    if (eye_[0] == nullptr) {
        return;
    }
    CellPosition cells[kInfoParticleMax];
    const int count = BuildClockCells(std::clamp(hour, 0, 23), std::clamp(minute, 0, 59), cells);
    BeginInfo(InfoMode::kClock);
    particle_count_ = count;
    particle_size_ = kClockCellSize;
    for (int i = 0; i < kInfoParticleMax; ++i) {
        if (i < count) {
            particle_cell_x_[i] = cells[i].x;
            particle_cell_y_[i] = cells[i].y;
            lv_obj_set_size(particle_[i], kClockCellSize, kClockCellSize);
            lv_obj_set_style_bg_color(particle_[i], lv_color_hex(config_.eye_color_rgb), 0);
        }
        SetHidden(particle_[i], i >= count);
    }
}

void EyesDisplay::ShowWeather(const WeatherReading& reading) {
    if (eye_[0] == nullptr) {
        return;
    }
    DisplayLockGuard lock(this);
    CellPosition cells[kInfoParticleMax];
    int degree_x = 0;
    const int count = BuildTemperatureCells(reading.temperature_c, cells, degree_x);
    BeginInfo(InfoMode::kWeather);
    weather_reading_ = reading;
    particle_count_ = count;
    particle_size_ = kTempCellSize;
    for (int i = 0; i < kInfoParticleMax; ++i) {
        if (i < count) {
            particle_cell_x_[i] = cells[i].x;
            particle_cell_y_[i] = cells[i].y;
            lv_obj_set_size(particle_[i], kTempCellSize, kTempCellSize);
            lv_obj_set_style_bg_color(particle_[i], kTempColor, 0);
        }
        SetHidden(particle_[i], i >= count);
    }
    lv_obj_set_x(degree_outer_, degree_x + 3);
    lv_obj_set_x(degree_inner_, degree_x + 5);

    const int groups = GroupsForKind(reading.kind);
    const lv_color_t cloud_color = (groups & kGroupDarkCloud) ? kCloudDark : kCloudLight;
    for (int i = 0; i < 4; ++i) SetHidden(ray_[i], !(groups & kGroupSun));
    SetHidden(sun_disc_, !(groups & kGroupSun));
    SetHidden(sun_core_, !(groups & kGroupSun));
    SetHidden(small_sun_, !(groups & kGroupSmallSun));
    for (int i = 0; i < 3; ++i) {
        SetHidden(cloud_[i], !(groups & kGroupCloud));
        lv_obj_set_style_bg_color(cloud_[i], cloud_color, 0);
        SetHidden(drop_[i], !(groups & kGroupDrops));
        SetHidden(flake_[i], !(groups & kGroupFlakes));
        SetHidden(fog_[i], !(groups & kGroupFog));
        lv_obj_set_style_opa(drop_[i], LV_OPA_TRANSP, 0);
        lv_obj_set_style_opa(flake_[i], LV_OPA_TRANSP, 0);
        drop_y_[i] = {kWeatherIconY + kPrecipitationTop, kWeatherIconY + kPrecipitationTop};
        flake_y_[i] = {kWeatherIconY + kPrecipitationTop, kWeatherIconY + kPrecipitationTop};
        fog_dx_[i] = {0, 0};
    }
    for (int i = 0; i < 2; ++i) {
        SetHidden(bolt_[i], !(groups & kGroupBolt));
        bolt_fade_[i] = {0, 0};
        lv_obj_set_style_opa(bolt_[i], LV_OPA_TRANSP, 0);
    }
    ray_angle_ = {0, 0};
    cloud_bob_ = {0, 0};

    lv_label_set_text(max_label_, (std::string(LV_SYMBOL_UP) + std::to_string(reading.max_c)).c_str());
    lv_label_set_text(min_label_, (std::string(LV_SYMBOL_DOWN) + std::to_string(reading.min_c)).c_str());
    lv_label_set_text(humidity_label_, (std::to_string(reading.humidity_percent) + "%").c_str());
    lv_label_set_text(place_label_, AsciiOnly(reading.place, 18).c_str());
}

void EyesDisplay::StepInfo(bool listening, bool speaking) {
    info_saw_speaking_ = info_saw_speaking_ || speaking;
    const int dismiss_tick = info_mode_ == InfoMode::kClock ? kClockHoldEndTick : kWeatherFadeOutTick;
    if (listening && info_saw_speaking_ && info_tick_ < dismiss_tick) {
        info_tick_ = dismiss_tick;
    }
    const int tick = info_tick_++;
    const bool running = info_mode_ == InfoMode::kClock ? StepInfoClock(tick) : StepInfoWeather(tick);
    if (!running) {
        FinishInfo();
    }
}

bool EyesDisplay::StepInfoClock(int tick) {
    if (tick == 0) {
        for (int i = 0; i < particle_count_; ++i) {
            const int side = i % 2;
            const int width = std::max(1, shown_geometry_.width);
            const int height = std::max(1, shown_geometry_.open_height);
            const int x = LV_HOR_RES / 2 + shown_geometry_.center_x[side] - width / 2 + (i * 7) % width - particle_size_ / 2;
            const int y = LV_VER_RES / 2 + shown_geometry_.center_y - height / 2 + (i * 11) % height - particle_size_ / 2;
            particle_scatter_x_[i] = x;
            particle_scatter_y_[i] = y;
            particle_x_[i] = {x, x};
            particle_y_[i] = {y, y};
            lv_obj_set_pos(particle_[i], x, y);
        }
        SetFadeTarget(info_scene_, info_fade_.target_percent, true);
        SetEyesVisible(false);
        info_eye_scale_percent_ = kInfoEyeShrinkPercent;
        ApplyShape();
    }
    for (int i = 0; i < particle_count_; ++i) {
        const int stagger = (i * 5) % kClockStaggerTicks;
        if (tick == kClockFormStartTick + stagger) {
            particle_x_[i].target = particle_cell_x_[i];
            particle_y_[i].target = particle_cell_y_[i];
        }
        if (tick == kClockHoldEndTick + stagger) {
            particle_x_[i].target = particle_scatter_x_[i];
            particle_y_[i].target = particle_scatter_y_[i];
        }
    }
    if (tick == kClockEyesBackTick) {
        SetEyesVisible(true);
        info_eye_scale_percent_ = 100;
        ApplyShape();
    }
    if (tick == kClockParticlesFadeTick) {
        SetFadeTarget(info_scene_, info_fade_.target_percent, false);
    }
    return tick + 1 < kClockEndTick;
}

bool EyesDisplay::StepInfoWeather(int tick) {
    if (tick == 0) {
        for (int i = 0; i < particle_count_; ++i) {
            particle_x_[i] = {particle_cell_x_[i], particle_cell_x_[i]};
            particle_y_[i] = {particle_cell_y_[i], particle_cell_y_[i]};
            lv_obj_set_pos(particle_[i], particle_cell_x_[i], particle_cell_y_[i]);
        }
        SetFadeTarget(info_scene_, info_fade_.target_percent, true);
        SetFadeTarget(weather_scene_, weather_fade_.target_percent, true);
        info_eye_scale_percent_ = kWeatherEyeScalePercent;
        info_offset_y_ = kWeatherEyeOffsetY;
        ApplyShape();
    }

    if (tick < kWeatherEyesBackTick) {
        const int gaze = kWeatherGazePath[(tick / kWeatherGazeHoldTicks) % 4];
        if (gaze != info_gaze_y_) {
            info_gaze_y_ = gaze;
            ApplyShape();
        }
    }

    const int groups = GroupsForKind(weather_reading_.kind);
    ray_angle_.target = tick * kRayAngleStepDeg;
    cloud_bob_.target = (tick / kCloudBobPeriodTicks) % 2 * 2;
    for (int i = 0; i < 3; ++i) {
        const int drop_phase = (tick + i * 8) % kDropPeriodTicks;
        drop_y_[i].target = kWeatherIconY + kPrecipitationTop + drop_phase * kPrecipitationTravel / kDropPeriodTicks;
        if (drop_phase == 0) {
            drop_y_[i].shown = drop_y_[i].target;
        }
        const int flake_phase = (tick + i * 12) % kFlakePeriodTicks;
        flake_y_[i].target = kWeatherIconY + kPrecipitationTop + flake_phase * kPrecipitationTravel / kFlakePeriodTicks;
        if (flake_phase == 0) {
            flake_y_[i].shown = flake_y_[i].target;
        }
        if (groups & kGroupDrops) {
            lv_obj_set_style_opa(drop_[i], PrecipitationOpacityPercent(drop_phase, kDropPeriodTicks) * LV_OPA_COVER / 100, 0);
        }
        if (groups & kGroupFlakes) {
            lv_obj_set_style_opa(flake_[i], PrecipitationOpacityPercent(flake_phase, kFlakePeriodTicks) * LV_OPA_COVER / 100, 0);
        }
        fog_dx_[i].target = (i % 2 == 0 ? 1 : -1) * ((tick / kCloudBobPeriodTicks) % 2) * 4;
    }
    if (groups & kGroupBolt) {
        for (int i = 0; i < 2; ++i) {
            SetFadeTarget(bolt_[i], bolt_fade_[i].target_percent,
                          tick % kBoltPeriodTicks < kBoltOnTicks && tick < kWeatherFadeOutTick);
        }
    }

    if (tick == kWeatherFadeOutTick) {
        SetFadeTarget(info_scene_, info_fade_.target_percent, false);
        SetFadeTarget(weather_scene_, weather_fade_.target_percent, false);
    }
    if (tick == kWeatherEyesBackTick) {
        info_eye_scale_percent_ = 100;
        info_offset_y_ = 0;
        info_gaze_y_ = 0;
        ApplyShape();
    }
    return tick + 1 < kWeatherEndTick;
}

void EyesDisplay::StepInfoProps() {
    for (int i = 0; i < particle_count_; ++i) {
        const int before_x = particle_x_[i].shown;
        const int before_y = particle_y_[i].shown;
        particle_x_[i].shown = EaseTowardPercent(before_x, particle_x_[i].target, kParticleEasePercent);
        particle_y_[i].shown = EaseTowardPercent(before_y, particle_y_[i].target, kParticleEasePercent);
        if (particle_x_[i].shown != before_x || particle_y_[i].shown != before_y) {
            lv_obj_set_pos(particle_[i], particle_x_[i].shown, particle_y_[i].shown);
        }
    }
    if (info_mode_ != InfoMode::kWeather) {
        return;
    }
    if (EaseProp(ray_angle_.shown, ray_angle_.target)) {
        for (int i = 0; i < 4; ++i) {
            lv_obj_set_style_transform_rotation(ray_[i], (ray_angle_.shown + 45 * i) * 10, 0);
        }
    }
    if (EaseProp(cloud_bob_.shown, cloud_bob_.target)) {
        lv_obj_set_y(cloud_[0], kWeatherIconY + 22 + cloud_bob_.shown);
        lv_obj_set_y(cloud_[1], kWeatherIconY + 10 + cloud_bob_.shown);
        lv_obj_set_y(cloud_[2], kWeatherIconY + 6 + cloud_bob_.shown);
    }
    for (int i = 0; i < 3; ++i) {
        if (EaseProp(drop_y_[i].shown, drop_y_[i].target)) {
            lv_obj_set_y(drop_[i], drop_y_[i].shown);
        }
        if (EaseProp(flake_y_[i].shown, flake_y_[i].target)) {
            lv_obj_set_y(flake_[i], flake_y_[i].shown);
        }
        if (EaseProp(fog_dx_[i].shown, fog_dx_[i].target)) {
            lv_obj_set_x(fog_[i], kWeatherIconX + 10 + (i % 2) * 6 + fog_dx_[i].shown);
        }
    }
}
