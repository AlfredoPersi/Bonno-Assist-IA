#include "bono_wiz_light.h"

#include <algorithm>

std::string BuildWizPilotMessage(bool power_on, int brightness_percent) {
    const int dimming = std::clamp(brightness_percent, 10, 100);
    return std::string("{\"id\":1,\"method\":\"setPilot\",\"params\":{\"state\":") + (power_on ? "true" : "false") +
           ",\"dimming\":" + std::to_string(dimming) + "}}";
}
