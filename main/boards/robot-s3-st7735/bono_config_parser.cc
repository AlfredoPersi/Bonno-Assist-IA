#include "bono_config_parser.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "cJSON.h"

namespace {

constexpr size_t kHeaderSize = 16;
constexpr size_t kMaxJsonBytes = 4080;
constexpr uint16_t kFormatVersion = 1;
constexpr const char* kActivityKeys[kBonoActivityCount] = {
    "look_around", "follow_ball", "snooze", "cross_eyes", "wander",
    "resize_eyes", "read_book", "pet", "cook", "clock"};

uint16_t ReadU16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }

uint32_t ReadU32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}

int HexDigitValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

uint32_t ColorOrDefault(const cJSON* root, const char* key, uint32_t fallback) {
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(root, key);
    if (!cJSON_IsString(item) || item->valuestring == nullptr) return fallback;
    const char* text = item->valuestring;
    if (std::strlen(text) != 7 || text[0] != '#') return fallback;
    uint32_t rgb = 0;
    for (int i = 1; i < 7; ++i) {
        int digit = HexDigitValue(text[i]);
        if (digit < 0) return fallback;
        rgb = (rgb << 4) | static_cast<uint32_t>(digit);
    }
    return rgb;
}

bool NumberOf(const cJSON* root, const char* key, double& value_out) {
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(root, key);
    if (!cJSON_IsNumber(item) || !std::isfinite(item->valuedouble)) return false;
    value_out = item->valuedouble;
    return true;
}

// Clamp before rounding so huge values never overflow; ties round half-to-even like Python.
int ClampedRoundedInt(const cJSON* root, const char* key, int fallback, int low, int high) {
    double value;
    if (!NumberOf(root, key, value)) return fallback;
    return static_cast<int>(std::nearbyint(std::min(std::max(value, double(low)), double(high))));
}

int ClampedSecondsToMs(const cJSON* root, const char* key, int fallback_ms, int low_s, int high_s,
                       bool one_decimal) {
    double value;
    if (!NumberOf(root, key, value)) return fallback_ms;
    value = std::min(std::max(value, double(low_s)), double(high_s));
    value = one_decimal ? std::nearbyint(value * 10.0) / 10.0 : std::nearbyint(value);
    return static_cast<int>(std::nearbyint(value * 1000.0));
}

bool BoolOrDefault(const cJSON* parent, const char* key, bool fallback) {
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(parent, key);
    return cJSON_IsBool(item) ? cJSON_IsTrue(item) : fallback;
}

uint16_t ActivitiesMaskOf(const cJSON* root) {
    const cJSON* activities = cJSON_GetObjectItemCaseSensitive(root, "activities");
    uint16_t mask = 0;
    for (int i = 0; i < kBonoActivityCount; ++i) {
        bool enabled = cJSON_IsObject(activities) ? BoolOrDefault(activities, kActivityKeys[i], true) : true;
        if (enabled) mask |= static_cast<uint16_t>(1u << i);
    }
    return mask;
}

}  // namespace

BonoConfig BonoConfigDefaults() {
    BonoConfig config;
    config.eye_color_rgb = 0x7DF9FF;
    config.eye_width_percent = 100;
    config.eye_height_percent = 100;
    config.eye_gap_px = 18;
    config.blink_min_ms = 2500;
    config.blink_max_ms = 5500;
    config.idle_enabled = true;
    config.idle_delay_min_ms = 20000;
    config.idle_delay_max_ms = 40000;
    config.idle_duration_percent = 100;
    config.activities_mask = static_cast<uint16_t>((1u << kBonoActivityCount) - 1);
    config.listening_scale_percent = 135;
    config.speaking_scale_percent = 62;
    config.assistant_text_color_rgb = 0xFFFFFF;
    return config;
}

uint32_t BonoCrc32(const uint8_t* data, size_t size) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

BonoImageStatus BonoExtractJson(const uint8_t* image, size_t size, std::string& json_out) {
    json_out.clear();
    if (image == nullptr || size < kHeaderSize) return BonoImageStatus::kBadLength;
    static const uint8_t kBlankMagic[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    if (std::memcmp(image, kBlankMagic, 4) == 0) return BonoImageStatus::kBlank;
    if (std::memcmp(image, "BONO", 4) != 0) return BonoImageStatus::kBadMagic;
    if (ReadU16(image + 4) != kFormatVersion) return BonoImageStatus::kBadVersion;
    size_t length = ReadU16(image + 6);
    if (length == 0 || length > kMaxJsonBytes || kHeaderSize + length > size) {
        return BonoImageStatus::kBadLength;
    }
    const uint8_t* payload = image + kHeaderSize;
    if (BonoCrc32(payload, length) != ReadU32(image + 8)) return BonoImageStatus::kBadCrc;
    json_out.assign(reinterpret_cast<const char*>(payload), length);
    return BonoImageStatus::kOk;
}

BonoConfig BonoParseJson(const char* json, size_t length) {
    BonoConfig config = BonoConfigDefaults();
    if (json == nullptr) return config;
    cJSON* root = cJSON_ParseWithLength(json, length);
    if (root == nullptr) return config;
    if (!cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return config;
    }
    config.eye_color_rgb = ColorOrDefault(root, "eye_color", config.eye_color_rgb);
    config.assistant_text_color_rgb =
        ColorOrDefault(root, "assistant_text_color", config.assistant_text_color_rgb);
    config.eye_width_percent = ClampedRoundedInt(root, "eye_width_percent", config.eye_width_percent, 50, 150);
    config.eye_height_percent = ClampedRoundedInt(root, "eye_height_percent", config.eye_height_percent, 50, 150);
    config.eye_gap_px = ClampedRoundedInt(root, "eye_gap_px", config.eye_gap_px, 6, 30);
    config.blink_min_ms = ClampedSecondsToMs(root, "blink_min_s", config.blink_min_ms, 1, 15, true);
    config.blink_max_ms = ClampedSecondsToMs(root, "blink_max_s", config.blink_max_ms, 1, 15, true);
    config.idle_enabled = BoolOrDefault(root, "idle_enabled", config.idle_enabled);
    config.idle_delay_min_ms = ClampedSecondsToMs(root, "idle_delay_min_s", config.idle_delay_min_ms, 5, 600, false);
    config.idle_delay_max_ms = ClampedSecondsToMs(root, "idle_delay_max_s", config.idle_delay_max_ms, 5, 600, false);
    config.idle_duration_percent =
        ClampedRoundedInt(root, "idle_duration_percent", config.idle_duration_percent, 25, 400);
    config.listening_scale_percent =
        ClampedRoundedInt(root, "listening_scale_percent", config.listening_scale_percent, 100, 180);
    config.speaking_scale_percent =
        ClampedRoundedInt(root, "speaking_scale_percent", config.speaking_scale_percent, 40, 100);
    config.activities_mask = ActivitiesMaskOf(root);
    cJSON_Delete(root);
    if (config.blink_min_ms > config.blink_max_ms) std::swap(config.blink_min_ms, config.blink_max_ms);
    if (config.idle_delay_min_ms > config.idle_delay_max_ms) {
        std::swap(config.idle_delay_min_ms, config.idle_delay_max_ms);
    }
    return config;
}

const char* BonoImageStatusName(BonoImageStatus status) {
    switch (status) {
        case BonoImageStatus::kOk: return "ok";
        case BonoImageStatus::kBlank: return "blank";
        case BonoImageStatus::kBadMagic: return "bad_magic";
        case BonoImageStatus::kBadVersion: return "bad_version";
        case BonoImageStatus::kBadLength: return "bad_length";
        case BonoImageStatus::kBadCrc: return "bad_crc";
    }
    return "unknown";
}
