#pragma once

#include <string>

constexpr int kWizUdpPort = 38899;

std::string BuildWizPilotMessage(bool power_on, int brightness_percent);
