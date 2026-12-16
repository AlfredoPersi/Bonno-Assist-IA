#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

struct BonoConfig {
    uint32_t eye_color_rgb;
    int eye_width_percent;
    int eye_height_percent;
    int eye_gap_px;
    int blink_min_ms;
    int blink_max_ms;
    bool idle_enabled;
    int idle_delay_min_ms;
    int idle_delay_max_ms;
    int idle_duration_percent;
    uint16_t activities_mask;
    int listening_scale_percent;
    int speaking_scale_percent;
    uint32_t assistant_text_color_rgb;
};

constexpr int kBonoActivityCount = 10;

enum class BonoImageStatus { kOk, kBlank, kBadMagic, kBadVersion, kBadLength, kBadCrc };

BonoConfig BonoConfigDefaults();
uint32_t BonoCrc32(const uint8_t* data, size_t size);
BonoImageStatus BonoExtractJson(const uint8_t* image, size_t size, std::string& json_out);
BonoConfig BonoParseJson(const char* json, size_t length);
const char* BonoImageStatusName(BonoImageStatus status);
