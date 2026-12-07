#include "bono_config_loader.h"

#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_partition.h>

#include <string>

#define TAG "BonoConfig"

namespace {

constexpr size_t kBonoPartitionSize = 4096;
constexpr uint8_t kBonoPartitionSubtype = 0x40;

BonoConfig DefaultsWithLog(const char* reason) {
    ESP_LOGW(TAG, "using defaults: %s", reason);
    return BonoConfigDefaults();
}

}  // namespace

BonoConfig LoadBonoConfig() {
    const esp_partition_t* partition = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA, static_cast<esp_partition_subtype_t>(kBonoPartitionSubtype), "bono_cfg");
    if (partition == nullptr) {
        return DefaultsWithLog("partition not found");
    }

    uint8_t* image = static_cast<uint8_t*>(heap_caps_malloc(kBonoPartitionSize, MALLOC_CAP_8BIT));
    if (image == nullptr || esp_partition_read(partition, 0, image, kBonoPartitionSize) != ESP_OK) {
        heap_caps_free(image);
        return DefaultsWithLog("read failed");
    }

    std::string json;
    BonoImageStatus status = BonoExtractJson(image, kBonoPartitionSize, json);
    heap_caps_free(image);
    if (status != BonoImageStatus::kOk) {
        return DefaultsWithLog(BonoImageStatusName(status));
    }

    BonoConfig config = BonoParseJson(json.c_str(), json.size());
    ESP_LOGI(TAG, "loaded: eye=#%06lx w=%d%% h=%d%% gap=%d idle=%d activities=0x%03x",
             static_cast<unsigned long>(config.eye_color_rgb), config.eye_width_percent,
             config.eye_height_percent, config.eye_gap_px, config.idle_enabled ? 1 : 0,
             static_cast<unsigned>(config.activities_mask));
    return config;
}
