#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

#include "bono_config_parser.h"

namespace {

int g_failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::printf("    CHECK failed %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                                    \
        }                                                                    \
    } while (0)

struct GoldenVector {
    const char* name;
    const char* image_hex_prefix;
    const char* normalized_json;
};

const GoldenVector kVectors[] = {
    {"defaults",
     "424f4e4f0100de01a36485d8000000007b2261637469766974696573223a7b22636c6f636b223a747275652c22636f6f6b223a747275652c2263726f73735f65",
     R"({"activities":{"clock":true,"cook":true,"cross_eyes":true,"follow_ball":true,"look_around":true,"pet":true,"read_book":true,"resize_eyes":true,"snooze":true,"wander":true},"assistant_text_color":"#FFFFFF","blink_max_s":5.5,"blink_min_s":2.5,"eye_color":"#7DF9FF","eye_gap_px":18,"eye_height_percent":100,"eye_width_percent":100,"idle_delay_max_s":40,"idle_delay_min_s":20,"idle_duration_percent":100,"idle_enabled":true,"listening_scale_percent":135,"speaking_scale_percent":62})"},
    {"custom_profile",
     "424f4e4f0100e1012d8ad11b000000007b2261637469766974696573223a7b22636c6f636b223a747275652c22636f6f6b223a66616c73652c2263726f73735f",
     R"({"activities":{"clock":true,"cook":false,"cross_eyes":true,"follow_ball":true,"look_around":true,"pet":false,"read_book":true,"resize_eyes":true,"snooze":false,"wander":true},"assistant_text_color":"#00FF00","blink_max_s":8.5,"blink_min_s":1.5,"eye_color":"#FF8800","eye_gap_px":24,"eye_height_percent":80,"eye_width_percent":120,"idle_delay_max_s":90,"idle_delay_min_s":30,"idle_duration_percent":200,"idle_enabled":false,"listening_scale_percent":150,"speaking_scale_percent":50})"},
    {"out_of_range_profile",
     "424f4e4f0100df01dd7206ee000000007b2261637469766974696573223a7b22636c6f636b223a747275652c22636f6f6b223a747275652c2263726f73735f65",
     R"({"activities":{"clock":true,"cook":true,"cross_eyes":true,"follow_ball":true,"look_around":false,"pet":true,"read_book":true,"resize_eyes":true,"snooze":true,"wander":true},"assistant_text_color":"#FFFFFF","blink_max_s":9.0,"blink_min_s":3.0,"eye_color":"#7DF9FF","eye_gap_px":6,"eye_height_percent":50,"eye_width_percent":150,"idle_delay_max_s":600,"idle_delay_min_s":10,"idle_duration_percent":400,"idle_enabled":true,"listening_scale_percent":100,"speaking_scale_percent":100})"},
};

std::vector<uint8_t> HexToBytes(const std::string& hex) {
    std::vector<uint8_t> bytes;
    for (size_t i = 0; i + 1 < hex.size(); i += 2) {
        bytes.push_back(static_cast<uint8_t>(std::strtoul(hex.substr(i, 2).c_str(), nullptr, 16)));
    }
    return bytes;
}

std::vector<uint8_t> BuildImage(const std::string& json, uint16_t version = 1) {
    std::vector<uint8_t> image(4096, 0xFF);
    uint32_t crc = BonoCrc32(reinterpret_cast<const uint8_t*>(json.data()), json.size());
    std::memcpy(&image[0], "BONO", 4);
    image[4] = version & 0xFF;
    image[5] = version >> 8;
    image[6] = json.size() & 0xFF;
    image[7] = json.size() >> 8;
    for (int i = 0; i < 4; ++i) image[8 + i] = (crc >> (8 * i)) & 0xFF;
    for (int i = 12; i < 16; ++i) image[i] = 0;
    std::memcpy(&image[16], json.data(), json.size());
    return image;
}

BonoConfig Parse(const std::string& json) { return BonoParseJson(json.data(), json.size()); }

bool SameConfig(const BonoConfig& a, const BonoConfig& b) {
    return a.eye_color_rgb == b.eye_color_rgb && a.eye_width_percent == b.eye_width_percent &&
           a.eye_height_percent == b.eye_height_percent && a.eye_gap_px == b.eye_gap_px &&
           a.blink_min_ms == b.blink_min_ms && a.blink_max_ms == b.blink_max_ms &&
           a.idle_enabled == b.idle_enabled && a.idle_delay_min_ms == b.idle_delay_min_ms &&
           a.idle_delay_max_ms == b.idle_delay_max_ms &&
           a.idle_duration_percent == b.idle_duration_percent &&
           a.activities_mask == b.activities_mask &&
           a.listening_scale_percent == b.listening_scale_percent &&
           a.speaking_scale_percent == b.speaking_scale_percent &&
           a.assistant_text_color_rgb == b.assistant_text_color_rgb;
}

void defaults_match_spec() {
    BonoConfig c = BonoConfigDefaults();
    CHECK(c.eye_color_rgb == 0x7DF9FF);
    CHECK(c.eye_width_percent == 100 && c.eye_height_percent == 100);
    CHECK(c.eye_gap_px == 18);
    CHECK(c.blink_min_ms == 2500 && c.blink_max_ms == 5500);
    CHECK(c.idle_enabled);
    CHECK(c.idle_delay_min_ms == 20000 && c.idle_delay_max_ms == 40000);
    CHECK(c.idle_duration_percent == 100);
    CHECK(c.activities_mask == 0x3FF);
    CHECK(c.listening_scale_percent == 135 && c.speaking_scale_percent == 62);
    CHECK(c.assistant_text_color_rgb == 0xFFFFFF);
}

void crc32_known_value() {
    const char* text = "123456789";
    CHECK(BonoCrc32(reinterpret_cast<const uint8_t*>(text), 9) == 0xCBF43926u);
}

void extract_ok_for_vector_images() {
    for (const GoldenVector& v : kVectors) {
        std::vector<uint8_t> golden = HexToBytes(v.image_hex_prefix);
        std::vector<uint8_t> image = BuildImage(v.normalized_json);
        CHECK(golden.size() == 64);
        CHECK(std::memcmp(golden.data(), image.data(), golden.size()) == 0);
        std::string json;
        CHECK(BonoExtractJson(image.data(), image.size(), json) == BonoImageStatus::kOk);
        CHECK(json == v.normalized_json);
    }
}

void blank_partition_is_blank() {
    std::vector<uint8_t> image(4096, 0xFF);
    std::string json;
    CHECK(BonoExtractJson(image.data(), image.size(), json) == BonoImageStatus::kBlank);
}

void bad_magic() {
    std::vector<uint8_t> image = BuildImage(kVectors[0].normalized_json);
    image[0] = 'X';
    std::string json;
    CHECK(BonoExtractJson(image.data(), image.size(), json) == BonoImageStatus::kBadMagic);
}

void bad_version() {
    std::vector<uint8_t> image = BuildImage(kVectors[0].normalized_json, 2);
    std::string json;
    CHECK(BonoExtractJson(image.data(), image.size(), json) == BonoImageStatus::kBadVersion);
}

void length_past_4080_is_bad_length() {
    std::vector<uint8_t> image = BuildImage(kVectors[0].normalized_json);
    image[6] = 4081 & 0xFF;
    image[7] = 4081 >> 8;
    std::string json;
    CHECK(BonoExtractJson(image.data(), image.size(), json) == BonoImageStatus::kBadLength);
}

void flipped_json_byte_is_bad_crc() {
    std::vector<uint8_t> image = BuildImage(kVectors[0].normalized_json);
    image[20] ^= 0x01;
    std::string json;
    CHECK(BonoExtractJson(image.data(), image.size(), json) == BonoImageStatus::kBadCrc);
}

void parse_valid_json_maps_every_field() {
    BonoConfig c = Parse(kVectors[1].normalized_json);
    CHECK(c.eye_color_rgb == 0xFF8800);
    CHECK(c.eye_width_percent == 120 && c.eye_height_percent == 80);
    CHECK(c.eye_gap_px == 24);
    CHECK(c.blink_min_ms == 1500 && c.blink_max_ms == 8500);
    CHECK(!c.idle_enabled);
    CHECK(c.idle_delay_min_ms == 30000 && c.idle_delay_max_ms == 90000);
    CHECK(c.idle_duration_percent == 200);
    CHECK(c.activities_mask == (0x3FF & ~(1 << 2) & ~(1 << 7) & ~(1 << 8)));
    CHECK(c.listening_scale_percent == 150 && c.speaking_scale_percent == 50);
    CHECK(c.assistant_text_color_rgb == 0x00FF00);
}

void parse_clamps_and_swaps() {
    BonoConfig c = Parse(kVectors[2].normalized_json);
    CHECK(c.eye_width_percent == 150 && c.eye_height_percent == 50 && c.eye_gap_px == 6);
    CHECK(c.blink_min_ms == 3000 && c.blink_max_ms == 9000);
    CHECK(c.idle_delay_min_ms == 10000 && c.idle_delay_max_ms == 600000);
    CHECK(c.idle_duration_percent == 400);
    CHECK(c.listening_scale_percent == 100 && c.speaking_scale_percent == 100);
    CHECK(c.activities_mask == (0x3FF & ~1));

    BonoConfig raw = Parse(
        R"({"blink_min_s":9,"blink_max_s":3,"idle_delay_min_s":900,"idle_delay_max_s":10,)"
        R"("eye_width_percent":500,"eye_height_percent":10,"eye_gap_px":1e30,"speaking_scale_percent":-5,)"
        R"("eye_color":"#abcdef","assistant_text_color":"red"})");
    CHECK(raw.blink_min_ms == 3000 && raw.blink_max_ms == 9000);
    CHECK(raw.idle_delay_min_ms == 10000 && raw.idle_delay_max_ms == 600000);
    CHECK(raw.eye_width_percent == 150 && raw.eye_height_percent == 50 && raw.eye_gap_px == 30);
    CHECK(raw.speaking_scale_percent == 40);
    CHECK(raw.eye_color_rgb == 0xABCDEF);
    CHECK(raw.assistant_text_color_rgb == 0xFFFFFF);

    BonoConfig rounding = Parse(R"({"eye_gap_px":10.5,"eye_width_percent":101.5,"blink_min_s":2.25})");
    CHECK(rounding.eye_gap_px == 10);
    CHECK(rounding.eye_width_percent == 102);
    CHECK(rounding.blink_min_ms == 2200);
}

void parse_missing_keys_use_defaults() {
    CHECK(SameConfig(Parse("{}"), BonoConfigDefaults()));
    BonoConfig c = Parse(R"({"eye_gap_px":20,"idle_enabled":"yes","blink_max_s":"x","activities":{"pet":"no"}})");
    BonoConfig expected = BonoConfigDefaults();
    expected.eye_gap_px = 20;
    CHECK(SameConfig(c, expected));
}

void parse_broken_json_returns_defaults() {
    CHECK(SameConfig(Parse("{\"eye_gap_px\":"), BonoConfigDefaults()));
    CHECK(SameConfig(Parse("[1,2]"), BonoConfigDefaults()));
    CHECK(SameConfig(Parse(""), BonoConfigDefaults()));
    CHECK(SameConfig(BonoParseJson(nullptr, 0), BonoConfigDefaults()));
}

void all_activities_false_gives_zero_mask() {
    BonoConfig c = Parse(
        R"({"activities":{"look_around":false,"follow_ball":false,"snooze":false,"cross_eyes":false,)"
        R"("wander":false,"resize_eyes":false,"read_book":false,"pet":false,"cook":false,"clock":false}})");
    CHECK(c.activities_mask == 0);
}

void status_names_are_distinct() {
    CHECK(std::strcmp(BonoImageStatusName(BonoImageStatus::kBadCrc), "bad_crc") == 0);
    CHECK(std::strcmp(BonoImageStatusName(BonoImageStatus::kOk), "ok") == 0);
}

}  // namespace

int main() {
    struct Case {
        const char* name;
        std::function<void()> run;
    };
    const Case cases[] = {
        {"defaults_match_spec", defaults_match_spec},
        {"crc32_known_value", crc32_known_value},
        {"extract_ok_for_vector_images", extract_ok_for_vector_images},
        {"blank_partition_is_blank", blank_partition_is_blank},
        {"bad_magic", bad_magic},
        {"bad_version", bad_version},
        {"length_past_4080_is_bad_length", length_past_4080_is_bad_length},
        {"flipped_json_byte_is_bad_crc", flipped_json_byte_is_bad_crc},
        {"parse_valid_json_maps_every_field", parse_valid_json_maps_every_field},
        {"parse_clamps_and_swaps", parse_clamps_and_swaps},
        {"parse_missing_keys_use_defaults", parse_missing_keys_use_defaults},
        {"parse_broken_json_returns_defaults", parse_broken_json_returns_defaults},
        {"all_activities_false_gives_zero_mask", all_activities_false_gives_zero_mask},
        {"status_names_are_distinct", status_names_are_distinct},
    };
    for (const Case& c : cases) {
        int before = g_failures;
        c.run();
        std::printf("%s %s\n", g_failures == before ? "PASS" : "FAIL", c.name);
    }
    std::printf("%s (%d failed checks)\n", g_failures ? "FAILED" : "ALL PASSED", g_failures);
    return g_failures ? 1 : 0;
}
