#pragma once

#include <cstdint>
#include <string>

constexpr int64_t kSecondsPerDay = 86400;
constexpr int64_t kMinValidEpoch = 1700000000;

bool ParseClockTime(const std::string& text, int& hour, int& minute);
int64_t NextClockOccurrence(int64_t now_epoch, int hour, int minute);
std::string FormatSpanishDateTime(int64_t epoch);
